#include "app_state.hpp"
#include "irc/irc_client.hpp"
#include "meow_core.hpp"
#include "notepad_pilot.hpp"
#include "private_cipher.hpp"
#include "profile_transfer.hpp"
#include "public_codec.hpp"
#include "replacement_history.hpp"
#include "state_lock.hpp"
#include "share_badges.hpp"
#include "../third_party/qrcodegen.h"
#include <msctf.h>
#include <sapi.h>

#include <Windows.h>
#include <Shellapi.h>
#include <commdlg.h>
#include <ShlObj.h>
#include <dwmapi.h>
#include <windowsx.h>
#include <WebView2.h>
#include <wincred.h>
#include "api_http.hpp"
#include <wrl.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <memory>
#include <string>
#include <thread>
#include <vector>

using Microsoft::WRL::Callback;
using Microsoft::WRL::ComPtr;

namespace {
void startInstalledInputService() {
    wchar_t module[MAX_PATH]{};
    if (!GetModuleFileNameW(nullptr, module, MAX_PATH)) return;
    const auto root = std::filesystem::path(module).parent_path();
    wchar_t configured[MAX_PATH]{}; DWORD configuredBytes=sizeof(configured);
    const auto input = RegGetValueW(HKEY_LOCAL_MACHINE,L"Software\\DreamWalk\\MeowProtocol\\Input",L"WeaselRoot",RRF_RT_REG_SZ,nullptr,configured,&configuredBytes)==ERROR_SUCCESS
        ? std::filesystem::path(configured) : root / L"weasel";
    const auto server = input / L"WeaselServer.exe";
    const auto deployer = input / L"WeaselDeployer.exe";
    if (!std::filesystem::exists(server) || !std::filesystem::exists(deployer))
        throw std::system_error(ERROR_FILE_NOT_FOUND, std::system_category());
    wchar_t roaming[MAX_PATH]{};
    if (FAILED(SHGetFolderPathW(nullptr, CSIDL_APPDATA, nullptr, SHGFP_TYPE_CURRENT, roaming))) return;
    const auto userData = std::filesystem::path(roaming) / L"DreamWalk" / L"MeowProtocol" / L"Rime";
    std::error_code error;
    std::filesystem::create_directories(userData, error);
    if (error) throw std::system_error(error);
    HKEY key{};
    if (RegCreateKeyExW(HKEY_CURRENT_USER, L"Software\\DreamWalk\\MeowProtocol\\Input", 0, nullptr, 0, KEY_SET_VALUE, nullptr, &key, nullptr) == ERROR_SUCCESS) {
        const auto value = userData.wstring();
        RegSetValueExW(key, L"RimeUserDir", 0, REG_SZ, reinterpret_cast<const BYTE*>(value.c_str()), static_cast<DWORD>((value.size() + 1) * sizeof(wchar_t)));
        RegCloseKey(key);
    }
    auto launch = [&](const std::filesystem::path& path, const wchar_t* args, bool wait) {
        std::wstring command = L"\"" + path.wstring() + L"\"";
        if (args) { command += L" "; command += args; }
        STARTUPINFOW startup{sizeof(startup)};
        PROCESS_INFORMATION process{};
        if (!CreateProcessW(path.c_str(), command.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, input.c_str(), &startup, &process))
            throw std::system_error(GetLastError(), std::system_category());
        DWORD exitCode = 0;
        if (wait) {
            WaitForSingleObject(process.hProcess, INFINITE);
            GetExitCodeProcess(process.hProcess, &exitCode);
        }
        CloseHandle(process.hThread);
        CloseHandle(process.hProcess);
        if (exitCode) throw std::system_error(exitCode, std::system_category());
    };
    const auto buildDefault = userData / L"build" / L"default.yaml";
    const auto installedDefault = input / L"data" / L"default.yaml";
    bool needDeploy = !std::filesystem::exists(buildDefault);
    if (!needDeploy && std::filesystem::exists(installedDefault) &&
        std::filesystem::last_write_time(buildDefault) < std::filesystem::last_write_time(installedDefault)) needDeploy = true;
    auto preferSimplifiedSchema = [&](const std::filesystem::path& file) {
        std::ifstream stream(file, std::ios::binary);
        if (!stream) return;
        std::string text((std::istreambuf_iterator<char>(stream)), std::istreambuf_iterator<char>());
        stream.close();
        const std::string key = "  - schema: luna_pinyin_simp";
        auto position = text.find(key);
        if (position == std::string::npos) return;
        auto lineStart = text.rfind('\n', position);
        auto lineEnd = text.find('\n', position);
        if (lineStart == std::string::npos || lineEnd == std::string::npos) return;
        std::string line = text.substr(lineStart + 1, lineEnd - lineStart - 1);
        text.erase(lineStart + 1, lineEnd - lineStart);
        auto schema = text.find("schema_list:");
        if (schema == std::string::npos) return;
        auto insert = text.find('\n', schema);
        if (insert == std::string::npos) return;
        text.insert(insert + 1, line + "\n");
        std::ofstream out(file, std::ios::binary | std::ios::trunc);
        out.write(text.data(), static_cast<std::streamsize>(text.size()));
    };
    if (needDeploy) launch(deployer, L"/deploy", true);
    if (!std::filesystem::exists(buildDefault))
        throw std::system_error(ERROR_INVALID_DATA, std::system_category());
    preferSimplifiedSchema(buildDefault);
    if (!FindWindowW(L"MeowProtocolIPCWindow_1.0", nullptr) && !FindWindowExW(HWND_MESSAGE, nullptr, L"MeowProtocolIPCWindow_1.0", nullptr)) launch(server, nullptr, false);
}
void requestInputService(HWND window) {
    static std::atomic_bool starting{false};
    if (starting.exchange(true)) return;
    std::thread([window] {
        try { startInstalledInputService(); }
        catch (const std::system_error& error) { PostMessageW(window, WM_APP+16, error.code().value(), 0); }
        catch (...) { PostMessageW(window, WM_APP+16, ERROR_GEN_FAILURE, 0); }
        starting=false;
    }).detach();
}
constexpr UINT kTrayMessage = WM_APP + 7;
constexpr UINT kIrcMessage = WM_APP + 8;
constexpr UINT_PTR kPilotTimer = 1;
constexpr UINT kTrayId = 42;

HINSTANCE g_instance{};
HWND g_window{};
ComPtr<ICoreWebView2Controller> g_controller;
ComPtr<ICoreWebView2> g_webview;
bool g_webviewInitializing=false;
bool g_webviewReady=false;
meow::AppState g_state;
meow::Engine g_engine;
meow::NotepadPilot g_pilot;
meow::ReplacementHistory g_history;
std::unique_ptr<meow::irc::Client> g_irc;
std::wstring g_undoHistoryId;
std::optional<meow::AppState> g_beforeConversion,g_afterConversion;
std::wstring g_lastIntegrationStatus;
std::wstring g_lastDiagnostic;
bool g_quitting = false;
bool g_undoPending=false;
ULONGLONG g_undoRequested=0;
std::string wideToUtf8(const std::wstring& value);

std::wstring foregroundExe(){
 DWORD pid=0;GetWindowThreadProcessId(GetForegroundWindow(),&pid);
 HANDLE process=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid);if(!process)return {};
 wchar_t image[32768]{};DWORD length=32768;bool ok=QueryFullProcessImageNameW(process,0,image,&length)!=FALSE;CloseHandle(process);
 if(!ok)return {};std::wstring path=image;auto pos=path.find_last_of(L"\\/");auto exe=path.substr(pos==std::wstring::npos?0:pos+1);
 std::transform(exe.begin(),exe.end(),exe.begin(),towlower);return exe;
}
std::wstring shareQrSvg(const std::wstring& payload){
    const auto data=wideToUtf8(payload);
    uint8_t temporary[qrcodegen_BUFFER_LEN_MAX]{},code[qrcodegen_BUFFER_LEN_MAX]{};
    if(!qrcodegen_encodeText(data.c_str(),temporary,code,qrcodegen_Ecc_MEDIUM,1,40,qrcodegen_Mask_AUTO,false))return {};
    const int size=qrcodegen_getSize(code),extent=size+8;
    std::wstring svg=L"<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"512\" height=\"512\" viewBox=\"0 0 "+std::to_wstring(extent)+L" "+std::to_wstring(extent)+L"\" shape-rendering=\"crispEdges\"><rect width=\"100%\" height=\"100%\" fill=\"#fff\"/><path fill=\"#26333d\" d=\"";
    for(int y=0;y<size;++y)for(int x=0;x<size;++x)if(qrcodegen_getModule(code,x,y))svg+=L"M"+std::to_wstring(x+4)+L" "+std::to_wstring(y+4)+L"h1v1h-1z";
    return svg+L"\"/></svg>";
}
std::wstring shareToken(const std::wstring& payload){
    static constexpr char alphabet[]="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
    const auto bytes=wideToUtf8(payload);std::wstring out;
    for(size_t i=0;i<bytes.size();i+=3){
        const unsigned a=static_cast<unsigned char>(bytes[i]);
        const unsigned b=i+1<bytes.size()?static_cast<unsigned char>(bytes[i+1]):0;
        const unsigned c=i+2<bytes.size()?static_cast<unsigned char>(bytes[i+2]):0;
        out+=alphabet[a>>2];out+=alphabet[((a&3)<<4)|(b>>4)];
        if(i+1<bytes.size())out+=alphabet[((b&15)<<2)|(c>>6)];
        if(i+2<bytes.size())out+=alphabet[c&63];
    }
    return out;
}
std::wstring shareHtmlEscape(const std::wstring& value){
    std::wstring out;for(wchar_t c:value){if(c==L'&')out+=L"&amp;";else if(c==L'<')out+=L"&lt;";else if(c==L'>')out+=L"&gt;";else if(c==L'\"')out+=L"&quot;";else if(c>=32)out+=c;}return out;
}
bool basicAllowed(){
 if(g_state.inputMode!=meow::InputMode::Basic)return false;
 const auto exe=foregroundExe();if(exe.empty())return false;
 for(const auto& rule:g_state.appRules){const auto split=rule.find(L'|');if(split!=std::wstring::npos&&rule.substr(0,split)==exe){const auto route=rule.substr(split+1);return route!=L"disabled"&&route!=L"ime";}}
 return true;
}

std::wstring utf8ToWide(const char* data, int size) {
    if (!data || size <= 0) return {};
    const int chars = MultiByteToWideChar(CP_UTF8, 0, data, size, nullptr, 0);
    std::wstring out(static_cast<size_t>(chars), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, data, size, out.data(), chars);
    return out;
}

std::string wideToUtf8(const std::wstring& value) {
    if (value.empty()) return {};
    const int bytes = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, value.data(), static_cast<int>(value.size()), nullptr, 0, nullptr, nullptr);
    if (bytes <= 0) return {};
    std::string out(static_cast<size_t>(bytes), '\0');
    WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, value.data(), static_cast<int>(value.size()), out.data(), bytes, nullptr, nullptr);
    return out;
}

std::wstring cleanProfileText(const std::wstring& input, int limit, const std::wstring& fallback = L"") {
    std::wstring out;
    for (size_t i = 0; i < input.size() && meow::Engine::codePointCount(out) < limit; ++i) {
        const wchar_t c = input[i];
        if (c < 0x20 || c == 0x7f || c == 0x202a || c == 0x202b || c == 0x202d || c == 0x202e || c == 0x2066 || c == 0x2067 || c == 0x2068 || c == 0x2069) continue;
        out += c;
        if (c >= 0xd800 && c <= 0xdbff && i + 1 < input.size() && input[i + 1] >= 0xdc00 && input[i + 1] <= 0xdfff) out += input[++i];
    }
    while (!out.empty() && iswspace(out.front())) out.erase(out.begin());
    while (!out.empty() && iswspace(out.back())) out.pop_back();
    return out.empty() ? fallback : out;
}

std::wstring communityEncode(const std::wstring& text) {
    std::string bytes = "MPC1" + wideToUtf8(text);
    static constexpr wchar_t symbols[] = {L'喵', L'咪', L'呜', L'嗷'};
    std::wstring out;
    out.reserve(bytes.size() * 4);
    for (unsigned char byte : bytes) {
        out += symbols[(byte >> 6) & 3]; out += symbols[(byte >> 4) & 3];
        out += symbols[(byte >> 2) & 3]; out += symbols[byte & 3];
    }
    return out;
}

std::wstring communityDecode(const std::wstring& text) {
    std::vector<unsigned char> values;
    values.reserve(text.size());
    for (wchar_t c : text) {
        if (iswspace(c) || c == L'·') continue;
        if (c == L'喵') values.push_back(0); else if (c == L'咪') values.push_back(1);
        else if (c == L'呜') values.push_back(2); else if (c == L'嗷') values.push_back(3); else return {};
    }
    if (values.size() % 4) return {};
    std::string bytes;
    bytes.reserve(values.size() / 4);
    for (size_t i = 0; i < values.size(); i += 4) bytes.push_back(static_cast<char>((values[i] << 6) | (values[i + 1] << 4) | (values[i + 2] << 2) | values[i + 3]));
    if (bytes.size() < 4 || bytes.substr(0, 4) != "MPC1") return {};
    return utf8ToWide(bytes.data() + 4, static_cast<int>(bytes.size() - 4));
}

std::wstring loadWebApp() {
    HRSRC resource = FindResourceW(g_instance, MAKEINTRESOURCEW(101), RT_RCDATA);
    if (!resource) return {};
    HGLOBAL loaded = LoadResource(g_instance, resource);
    const DWORD size = SizeofResource(g_instance, resource);
    const char* bytes = static_cast<const char*>(LockResource(loaded));
    auto html = utf8ToWide(bytes, static_cast<int>(size));
    if (auto scriptResource = FindResourceW(g_instance, MAKEINTRESOURCEW(103), RT_RCDATA)) {
        auto scriptData = LoadResource(g_instance, scriptResource);
        const auto script = utf8ToWide(static_cast<const char*>(LockResource(scriptData)), static_cast<int>(SizeofResource(g_instance, scriptResource)));
        const auto end = html.rfind(L"</body>");
        if (end != std::wstring::npos) html.insert(end, L"<script>" + script + L"</script>");
    }
    return html;
}

std::wstring extractNotepadAdapter() {
    HRSRC resource = FindResourceW(g_instance, MAKEINTRESOURCEW(102), RT_RCDATA);
    if (!resource) return {};
    HGLOBAL loaded = LoadResource(g_instance, resource);
    const DWORD size = SizeofResource(g_instance, resource);
    const BYTE* bytes = static_cast<const BYTE*>(LockResource(loaded));
    if (!bytes || !size) return {};
    const std::wstring directory = g_state.dataDirectory() + L"\\runtime";
    std::filesystem::create_directories(directory);
    const std::wstring path = directory + L"\\meow-notepad-0.1.dll";
    bool matches = false;
    {
        std::ifstream existing(std::filesystem::path(path), std::ios::binary);
        if (existing) {
            std::vector<BYTE> current((std::istreambuf_iterator<char>(existing)), std::istreambuf_iterator<char>());
            matches = current.size() == size && std::equal(current.begin(), current.end(), bytes);
        }
    }
    if (!matches) {
        const std::wstring temp = path + L".tmp";
        std::ofstream output(std::filesystem::path(temp), std::ios::binary | std::ios::trunc);
        output.write(reinterpret_cast<const char*>(bytes), size); output.close();
        if (!output || !MoveFileExW(temp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) return {};
    }
    return path;
}

size_t valueStart(const std::wstring& json, const std::wstring& key) {
    const std::wstring token = L"\"" + key + L"\"";
    size_t pos = json.find(token);
    if (pos == std::wstring::npos) return pos;
    pos = json.find(L':', pos + token.size());
    if (pos == std::wstring::npos) return pos;
    do { ++pos; } while (pos < json.size() && iswspace(json[pos]));
    return pos;
}

bool hasKey(const std::wstring& json, const std::wstring& key) { return valueStart(json, key) != std::wstring::npos; }

std::wstring getString(const std::wstring& json, const std::wstring& key, const std::wstring& fallback = L"") {
    size_t pos = valueStart(json, key);
    if (pos == std::wstring::npos || pos >= json.size() || json[pos] != L'"') return fallback;
    std::wstring out;
    for (++pos; pos < json.size(); ++pos) {
        wchar_t c = json[pos];
        if (c == L'"') return out;
        if (c == L'\\' && pos + 1 < json.size()) {
            wchar_t n = json[++pos];
            if (n == L'n') out += L'\n'; else if (n == L'r') out += L'\r'; else if (n == L't') out += L'\t'; else out += n;
        } else out += c;
    }
    return fallback;
}

int getInt(const std::wstring& json, const std::wstring& key, int fallback = 0) {
    size_t pos = valueStart(json, key); if (pos == std::wstring::npos) return fallback;
    wchar_t* end = nullptr; long value = std::wcstol(json.c_str() + pos, &end, 10);
    return end == json.c_str() + pos ? fallback : static_cast<int>(value);
}

bool getBool(const std::wstring& json, const std::wstring& key, bool fallback = false) {
    size_t pos = valueStart(json, key); if (pos == std::wstring::npos) return fallback;
    if (json.compare(pos, 4, L"true") == 0) return true;
    if (json.compare(pos, 5, L"false") == 0) return false;
    return fallback;
}

void postJson(const std::wstring& json) { if (g_webview) g_webview->PostWebMessageAsJson(json.c_str()); }
void toast(const std::wstring& message) { postJson(L"{\"type\":\"toast\",\"payload\":{\"message\":\"" + meow::jsonEscape(message) + L"\"}}"); }

void pushState() {
    postJson(L"{\"type\":\"state.changed\",\"payload\":" + g_state.stateJson(g_pilot.status(), g_pilot.diagnostic()) + L"}");
}

std::wstring clipboardText() {
    if (!OpenClipboard(g_window)) return {};
    std::wstring result;
    if (HANDLE data = GetClipboardData(CF_UNICODETEXT)) {
        const wchar_t* value = static_cast<const wchar_t*>(GlobalLock(data));
        if (value) { result = value; GlobalUnlock(data); }
    }
    CloseClipboard();
    return result;
}

bool setClipboardText(const std::wstring& text) {
    if (!OpenClipboard(g_window)) return false;
    EmptyClipboard();
    const size_t bytes = (text.size() + 1) * sizeof(wchar_t);
    HGLOBAL memory = GlobalAlloc(GMEM_MOVEABLE, bytes);
    if (!memory) { CloseClipboard(); return false; }
    void* data = GlobalLock(memory); memcpy(data, text.c_str(), bytes); GlobalUnlock(memory);
    if (!SetClipboardData(CF_UNICODETEXT, memory)) { GlobalFree(memory); CloseClipboard(); return false; }
    CloseClipboard(); return true;
}

void updateStartup(bool enabled) {
    HKEY key{};
    if (RegCreateKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", 0, nullptr, 0, KEY_SET_VALUE, nullptr, &key, nullptr) != ERROR_SUCCESS) return;
    if (enabled) {
        wchar_t exe[32768]{}; GetModuleFileNameW(nullptr, exe, DWORD(std::size(exe)));
        std::wstring quoted = L"\"" + std::wstring(exe) + L"\" --background";
        RegSetValueExW(key, L"MeowProtocol", 0, REG_SZ, reinterpret_cast<const BYTE*>(quoted.c_str()), DWORD((quoted.size()+1)*sizeof(wchar_t)));
    } else RegDeleteValueW(key, L"MeowProtocol");
    RegCloseKey(key);
}

void addTrayIcon() {
    NOTIFYICONDATAW data{sizeof(data)}; data.hWnd=g_window;data.uID=kTrayId;data.uFlags=NIF_MESSAGE|NIF_ICON|NIF_TIP;data.uCallbackMessage=kTrayMessage;
    data.hIcon=LoadIconW(g_instance,MAKEINTRESOURCEW(1));wcscpy_s(data.szTip,L"喵化协议 · 本地服务运行中");Shell_NotifyIconW(NIM_ADD,&data);
}

void removeTrayIcon() { NOTIFYICONDATAW data{sizeof(data)};data.hWnd=g_window;data.uID=kTrayId;Shell_NotifyIconW(NIM_DELETE,&data); }

void initializeWebView();
void showMainWindow() { ShowWindow(g_window, SW_SHOW); ShowWindow(g_window, SW_RESTORE); if(!g_controller&&!g_webviewInitializing)initializeWebView(); SetForegroundWindow(g_window); }

void showTrayMenu() {
    POINT point{}; GetCursorPos(&point); HMENU menu=CreatePopupMenu();
    AppendMenuW(menu,MF_STRING,1,L"打开喵化协议"); AppendMenuW(menu,MF_STRING,2,g_state.paused?L"恢复自动转换":L"暂停自动转换");
    AppendMenuW(menu,MF_SEPARATOR,0,nullptr); AppendMenuW(menu,MF_STRING,3,L"退出");
    SetForegroundWindow(g_window); const UINT command=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_RIGHTBUTTON,point.x,point.y,0,g_window,nullptr);DestroyMenu(menu);
    if(command==1)showMainWindow(); else if(command==2){g_state.paused=!g_state.paused;g_state.saveAll();pushState();} else if(command==3){g_quitting=true;DestroyWindow(g_window);}
}

void convertClipboard() {
    meow::StateLock stateLock;if(!stateLock)return;g_state.load();
    const auto source=clipboardText(); if(source.empty()){toast(L"剪贴板没有可转换的文字");return;}
    const bool reverse=g_state.faction==meow::Faction::VonNeumann;
    const auto result=reverse?g_engine.reverse(source,g_state.style):g_engine.convert(source,g_state.style);
    if(setClipboardText(result.text)){g_state.recordHotkey();if(reverse)g_state.recordReverse();else g_state.record(result,source);g_state.saveAll();pushState();toast(reverse?L"剪贴板已还原":L"剪贴板已喵化，可安全粘贴");}
}

void applyStyleFromMessage(const std::wstring& message) {
    g_state.style.suffix=meow::Engine::normalizeSuffix(getString(message,L"suffix",g_state.style.suffix));
    g_state.style.repeat=std::clamp(getInt(message,L"repeat",g_state.style.repeat),1,5);
    g_state.style.randomRepeat=getString(message,L"repeatMode",L"fixed")==L"random";
    g_state.style.probability=std::clamp(getInt(message,L"probability",g_state.style.probability),0,100);
    g_state.style.beforePunctuation=true;
    const auto cadence=getString(message,L"cadence",L"normal");
    g_state.style.cadence=cadence==L"more"?meow::Cadence::More:cadence==L"random"?meow::Cadence::Random:meow::Cadence::Normal;
    g_state.style.avoidDuplicates=getBool(message,L"dedupe",g_state.style.avoidDuplicates);
    if(g_state.style.suffix!=L"喵")g_state.unlock(L"beyond_meow");
}

void handleMessage(const std::wstring& message) {
    const auto requestType=getString(message,L"type");
    if(requestType==L"input.diagnose"){
        std::ifstream f(std::filesystem::path(g_state.dataDirectory())/L"input-diagnostic.txt",std::ios::binary);
        std::string bytes((std::istreambuf_iterator<char>(f)),{});
        const auto result=bytes.empty()?L"尚未收到转换记录。请在微信选中喵化输入法，完整输入你好。后再次检查。":utf8ToWide(bytes.data(),int(bytes.size()));
        postJson(L"{\"type\":\"input.diagnosis\",\"payload\":\""+meow::jsonEscape(result)+L"\"}");return;
    }
    if(requestType==L"api.get" || requestType==L"api.save"){
        std::wstring config;
        const bool save=requestType==L"api.save";
        wchar_t target[]=L"DreamWalk.MeowProtocol.Api";
        if(save){
            config=getString(message,L"config");
            CREDENTIALW cred{};cred.Type=CRED_TYPE_GENERIC;cred.TargetName=target;cred.Persist=CRED_PERSIST_LOCAL_MACHINE;
            cred.CredentialBlobSize=DWORD(config.size()*sizeof(wchar_t));cred.CredentialBlob=reinterpret_cast<BYTE*>(config.data());
            if(config.empty()||cred.CredentialBlobSize>CRED_MAX_CREDENTIAL_BLOB_SIZE||!CredWriteW(&cred,0)){
                postJson(L"{\"type\":\"api.config\",\"error\":\"无法保存到 Windows 凭据管理器，请检查配置长度\"}");return;
            }
        }else{PCREDENTIALW cred=nullptr;if(CredReadW(target,CRED_TYPE_GENERIC,0,&cred)){config.assign(reinterpret_cast<wchar_t*>(cred->CredentialBlob),cred->CredentialBlobSize/sizeof(wchar_t));CredFree(cred);}}
        postJson(L"{\"type\":\"api.config\",\"saved\":"+std::wstring(save?L"true":L"false")+L",\"config\":\""+meow::jsonEscape(config)+L"\"}");return;
    }
    if(requestType==L"api.chat"){
        std::thread([window=g_window,n=getString(message,L"n"),url=getString(message,L"endpoint"),key=getString(message,L"key"),body=wideToUtf8(getString(message,L"body"))]{
            std::wstring result=L"{\"type\":\"api.result\",\"n\":\""+meow::jsonEscape(n)+L"\"";
            try{auto data=apiHttp(url,key,body);result+=L",\"body\":\""+meow::jsonEscape(utf8ToWide(data.data(),int(data.size())))+L"\"";}
            catch(const std::wstring& error){result+=L",\"error\":\""+meow::jsonEscape(error)+L"\"";}
            catch(...){result+=L",\"error\":\"请求失败\"";}
            auto msg=std::make_unique<std::wstring>(result+L"}");if(PostMessageW(window,WM_APP+17,0,reinterpret_cast<LPARAM>(msg.get())))msg.release();
        }).detach();return;
    }
    if(requestType==L"profile.export"||requestType==L"profile.import"){
        const bool exporting=requestType==L"profile.export";
        wchar_t selected[MAX_PATH]{};
        OPENFILENAMEW dialog{sizeof(dialog)};dialog.hwndOwner=g_window;
        dialog.lpstrFilter=L"喵化协议加密档案 (*.meowprofile)\0*.meowprofile\0所有文件 (*.*)\0*.*\0\0";
        dialog.lpstrFile=selected;dialog.nMaxFile=MAX_PATH;dialog.lpstrDefExt=L"meowprofile";
        dialog.Flags=OFN_EXPLORER|OFN_PATHMUSTEXIST|(exporting?OFN_OVERWRITEPROMPT:OFN_FILEMUSTEXIST);
        if(!(exporting?GetSaveFileNameW(&dialog):GetOpenFileNameW(&dialog)))return;
        meow::StateLock transferLock;if(!transferLock){toast(L"档案正忙，请稍后重试");return;}
        g_state.load();if(exporting)g_state.saveAll();
        const auto nick=getString(message,L"nickname");
        if(exporting&&nick!=g_state.nickname){toast(L"导出昵称必须与当前档案昵称一致");return;}
        const auto result=exporting?meow::exportProfile(g_state.dataDirectory(),nick,getString(message,L"password"),selected):
            meow::importProfile(g_state.dataDirectory(),nick,getString(message,L"password"),selected);
        if(result.ok&&!exporting){g_state.load();pushState();}
        toast(result.message);return;
    }
    meow::StateLock stateLock;if(!stateLock){toast(L"本地状态正忙，请稍后重试");return;}
    g_state.load();
    const auto type=getString(message,L"type");
    if(type.rfind(L"replacement.",0)==0)g_history.open(g_state.dataDirectory());
    if(type==L"state.get"){pushState();return;}
    if(type==L"guide.get" || type==L"guide.complete"){
        const auto marker=std::filesystem::path(g_state.dataDirectory()) / L"guide-v1.done";
        if(type==L"guide.complete"){std::ofstream(marker).put('1');return;}
        const bool required=!g_state.factionChosen || !std::ifstream(marker).good();
        postJson(required ? L"{\"type\":\"guide.status\",\"payload\":{\"required\":true}}" : L"{\"type\":\"guide.status\",\"payload\":{\"required\":false}}");
        return;
    }
    if(type==L"profile.share"){
        const auto id=g_state.factionId();
        const auto value=id==L"turing"?g_state.turingMeows:id==L"von"?uint64_t(std::max(0,g_state.hair)):g_state.exploration;
        const auto factionName=id==L"turing"?L"图灵派":id==L"von"?L"冯·诺依曼派":L"中立派";
        const auto growthName=id==L"turing"?L"喵喵数量":id==L"von"?L"虚拟头发":L"探索值";
        std::wstring badges;size_t shown=0;
        for(const auto& badge:g_state.recentAchievements){if(shown++==3)break;badges+=L"<li>"+shareHtmlEscape(shareBadgeName(badge))+L"</li>";}
        if(badges.empty())badges=L"<li>等待点亮第一枚成就</li>";
        const auto html=L"<!doctype html><meta charset=utf-8><meta name=viewport content=\"width=device-width,initial-scale=1\"><title>喵化协议个人档案</title>"
            L"<style>body{margin:0;padding:24px;background:#f3ebf7;color:#382f45;font:17px/1.6 system-ui}main{max-width:480px;margin:auto;padding:28px;border-radius:24px;background:#fff;box-shadow:0 12px 40px #0002}h1{font-size:32px}b{color:#8657a3}li{margin:8px 0}</style>"
            L"<main><b>MEOW PROTOCOL · 个人档案</b><h1>"+shareHtmlEscape(g_state.nickname)+L"</h1><p>"+factionName+L"</p><p>"+growthName+L"："+std::to_wstring(value)+
            L"<br>累计转换："+std::to_wstring(g_state.conversions)+L" 句</p><b>最近点亮成就</b><ul>"+badges+L"</ul><small>代码保持严谨，生活允许卖萌。</small></main>";
        auto encoded=shareToken(html);for(auto& c:encoded){if(c==L'-')c=L'+';else if(c==L'_')c=L'/';}
        while(encoded.size()%4)encoded+=L'=';
        const auto url=L"data:text/html;base64,"+encoded;
        std::wstring plain=L"喵化协议 · 个人档案\n昵称："+g_state.nickname+L"\n派别："+factionName+L"\n"+growthName+L"："+std::to_wstring(value)+L"\n累计转换："+std::to_wstring(g_state.conversions)+L" 句";
        size_t badgeCount=0;for(const auto& badge:g_state.recentAchievements){if(badgeCount++==3)break;plain+=L"\n成就："+shareBadgeName(badge);}
        const auto svg=shareQrSvg(plain);
        const auto htmlSvg=shareQrSvg(url);
        if(svg.empty()){toast(L"个人档案太长，二维码无法生成；请缩短昵称");return;}
        postJson(L"{\"type\":\"profile.share\",\"payload\":{\"svg\":\""+meow::jsonEscape(svg)+L"\",\"htmlSvg\":\""+meow::jsonEscape(htmlSvg)+L"\",\"data\":\""+meow::jsonEscape(plain)+L"\",\"url\":\""+meow::jsonEscape(url)+L"\"}}");return;
    }
    if(type==L"input.global.set"){g_state.globalEnabled=getBool(message,L"enabled");g_pilot.reset();g_state.saveAll();pushState();return;}
    if(type==L"input.apps.set"||type==L"input.apps.remove"||type==L"input.apps.list"){
        if(type!=L"input.apps.list"){
            auto exe=getString(message,L"exe");std::transform(exe.begin(),exe.end(),exe.begin(),towlower);
            if(exe.empty()||exe.find_first_of(L"\\/|\r\n")!=std::wstring::npos||exe.size()>200){toast(L"请输入有效的程序文件名，例如 chrome.exe");return;}
            std::erase_if(g_state.appRules,[&](const auto& r){return r.substr(0,r.find(L'|'))==exe;});
            auto route=getString(message,L"route",L"auto");if(route!=L"auto"&&route!=L"basic"&&route!=L"ime"&&route!=L"disabled"){toast(L"无效路由");return;}
            if(type==L"input.apps.set")g_state.appRules.push_back(exe+L"|"+route);
            if(g_state.appRules.size()>=5)g_state.unlock(L"apps_5");
            g_state.saveAll();g_pilot.reset();
        }
        std::wstring rules=L"[";for(size_t i=0;i<g_state.appRules.size();++i){if(i)rules+=L',';rules+=L"\""+meow::jsonEscape(g_state.appRules[i])+L"\"";}
        postJson(L"{\"type\":\"input.apps.list\",\"payload\":"+rules+L"]}");return;
    }
    if(type==L"replacement.list"){postJson(L"{\"type\":\"replacement.list\",\"payload\":"+g_history.list()+L"}");return;}
    if(type==L"replacement.reveal"){postJson(L"{\"type\":\"replacement.reveal\",\"payload\":"+g_history.reveal(getString(message,L"recordId"))+L"}");return;}
    if(type==L"replacement.delete"){g_history.remove(getString(message,L"recordId"));postJson(L"{\"type\":\"replacement.list\",\"payload\":"+g_history.list()+L"}");return;}
    if(type==L"replacement.clear"){g_history.clear();postJson(L"{\"type\":\"replacement.list\",\"payload\":[]}");return;}
    if(type==L"replacement.undo"){toast(L"请回到目标应用按 Ctrl+Alt+F8，避免切换窗口后误修改");return;}
    if(type==L"cipher.private.encrypt"||type==L"cipher.private.decrypt"){
        const bool encrypt=type==L"cipher.private.encrypt";
        const auto password=getString(message,L"password");
        if(encrypt&&password!=getString(message,L"confirmation")){toast(L"两次输入的密码不一致");return;}
        auto result=encrypt?meow::privateEncrypt(getString(message,L"text"),password):meow::privateDecrypt(getString(message,L"text"),password);
        if(!result.ok){toast(result.error);return;}
        g_state.unlock(encrypt?L"cat_cryptographer":L"third_contact");g_state.saveAll();pushState();
        postJson(L"{\"type\":\"cipher.result\",\"payload\":{\"text\":\""+meow::jsonEscape(result.text)+L"\",\"mode\":\"private\"}}");return;
    }
    if(type==L"cipher.public.encode"||type==L"cipher.public.decode"){
        const auto result=type==L"cipher.public.encode"?meow::publicEncode(getString(message,L"text")):meow::publicDecode(getString(message,L"text"));
        if(!result.ok){toast(result.error);return;}
        postJson(L"{\"type\":\"cipher.result\",\"payload\":{\"text\":\""+meow::jsonEscape(result.text)+L"\",\"mode\":\"public\"}}");return;
    }
    if(type==L"convert.preview"){
        const auto text=getString(message,L"text");const bool reverse=getBool(message,L"reverse");
        const auto result=reverse?g_engine.reverse(text,g_state.style):g_engine.convert(text,g_state.style);
        postJson(L"{\"type\":\"preview.result\",\"payload\":{\"text\":\""+meow::jsonEscape(result.text)+L"\",\"convertedSentences\":"+std::to_wstring(result.convertedSentences)+L",\"protectedLines\":"+std::to_wstring(result.protectedLines)+L"}}");
        return;
    }
    if(type==L"style.save"){applyStyleFromMessage(message);g_state.styleCustomized=true;g_state.activePreset.clear();g_state.saveAll();pushState();toast(L"语言风格已保存");return;}
    if(type==L"style.cadence.set"){
        const auto cadence=getString(message,L"cadence",L"normal");
        if(cadence!=L"normal"&&cadence!=L"more"&&cadence!=L"random"){toast(L"无效的添加频率");return;}
        g_state.style.cadence=cadence==L"more"?meow::Cadence::More:cadence==L"random"?meow::Cadence::Random:meow::Cadence::Normal;
        g_state.style.beforePunctuation=true;g_state.activePreset.clear();g_state.saveAll();pushState();toast(L"添加频率已切换");return;
    }
    if(type==L"style.builtin.apply"){
        const auto id=getString(message,L"styleId",L"single-meow");
        g_state.style.suffix=(id==L"single-woof"||id==L"double-woof")?L"汪":id==L"woo"?L"呜～":L"喵";
        g_state.style.repeat=(id==L"double-meow"||id==L"double-woof")?2:1;
        g_state.style.randomRepeat=false;g_state.style.probability=100;g_state.style.beforePunctuation=true;g_state.styleCustomized=true;g_state.activePreset.clear();
        g_state.saveAll();pushState();toast(L"快捷风格已切换");return;
    }
    if(type==L"preset.create"){
        auto name=getString(message,L"name");if(name.empty())name=L"我的风格";applyStyleFromMessage(message);g_state.styleCustomized=true;
        const auto id=L"preset-"+std::to_wstring(GetTickCount64());g_state.presets.push_back({id,name,g_state.style});g_state.activePreset=id;g_state.unlock(L"style_creator");if(g_state.presets.size()>=5)g_state.unlock(L"own_school");if(g_state.presets.size()>=10)g_state.unlock(L"preset_collector");g_state.saveAll();pushState();toast(L"风格预设已保存");return;
    }
    if(type==L"preset.apply"){
        const auto id=getString(message,L"id");for(const auto& p:g_state.presets)if(p.id==id){g_state.style=p.style;g_state.styleCustomized=true;g_state.activePreset=id;break;}g_state.saveAll();pushState();return;
    }
    if(type==L"preset.delete"){
        const auto id=getString(message,L"id");g_state.presets.erase(std::remove_if(g_state.presets.begin(),g_state.presets.end(),[&](const auto& p){return p.id==id;}),g_state.presets.end());if(g_state.activePreset==id)g_state.activePreset.clear();g_state.saveAll();pushState();return;
    }
    if(type==L"faction.select"){
        const auto f=getString(message,L"faction");const auto chosen=f==L"von"?meow::Faction::VonNeumann:f==L"neutral"?meow::Faction::Neutral:meow::Faction::Turing;
        if(g_state.factionChosen&&chosen!=g_state.faction&&g_state.switchesRemaining()==0){toast(L"今天的阵营切换次数已用完（每天最多 3 次）");return;}
        g_state.selectFaction(chosen);g_state.saveAll();pushState();toast(L"阵营与主题已切换");return;
    }
    if(type==L"faction.sacrifice"){if(!g_state.sacrificeHair(1)){toast(L"献祭太频繁，每分钟最多 10 次");return;}g_state.saveAll();pushState();return;}
    if(type==L"input.mode.set"){
        const auto mode=getString(message,L"mode",L"hybrid");
        if(mode!=L"off"&&mode!=L"basic"&&mode!=L"hybrid"){toast(L"无效的输入模式");return;}
        ComPtr<ITfInputProcessorProfiles> profiles;
        auto hr=CoCreateInstance(CLSID_TF_InputProcessorProfiles,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&profiles));
        ComPtr<ITfInputProcessorProfileMgr> manager;
        if(SUCCEEDED(hr))hr=CoCreateInstance(CLSID_TF_InputProcessorProfiles,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(manager.GetAddressOf()));
        const CLSID service={0x75e97f12,0x6b41,0x42d2,{0x9f,0x74,0x21,0xb2,0xf8,0xa9,0x11,0xd4}};
        const GUID profile={0xa2f8a5c4,0x099b,0x44bf,{0x84,0xe5,0x33,0xc8,0x5d,0x4a,0xf5,0x9e}};
        if(mode==L"hybrid"){
            requestInputService(g_window);
            if(SUCCEEDED(hr)){
                hr=profiles->EnableLanguageProfile(service,0x0804,profile,TRUE);
                if(hr==S_OK)hr=manager->ActivateProfile(TF_PROFILETYPE_INPUTPROCESSOR,0x0804,service,profile,nullptr,
                    TF_IPPMF_FORSESSION|TF_IPPMF_ENABLEPROFILE|TF_IPPMF_DONTCARECURRENTINPUTLANGUAGE);
            }
            if(hr!=S_OK){toast(L"内置输入法未成功激活；请在 Windows 语言栏选择喵化输入法后重试。");return;}
        } else if(SUCCEEDED(hr)&&manager){
            manager->DeactivateProfile(TF_PROFILETYPE_INPUTPROCESSOR,0x0804,service,profile,nullptr,TF_IPPMF_FORSESSION);
        }
        g_pilot.reset();
        g_state.inputMode=mode==L"off"?meow::InputMode::Off:mode==L"basic"?meow::InputMode::Basic:meow::InputMode::Hybrid;
        g_state.globalEnabled=g_state.inputMode!=meow::InputMode::Off;
        g_state.integrationEnabled=g_state.globalEnabled;
        g_state.saveAll();pushState();
        toast(g_state.inputMode==meow::InputMode::Off?L"已关闭自动喵化":g_state.inputMode==meow::InputMode::Basic?L"已切换到基础模式":L"已切换到内置输入法模式");return;
    }
    if(type==L"irc.connect"){
        if(!g_irc)g_irc=std::make_unique<meow::irc::Client>([](std::string event){if(g_window)PostMessageW(g_window,kIrcMessage,0,reinterpret_cast<LPARAM>(new std::string(std::move(event))));});
        meow::irc::Config config;
        config.nickname=wideToUtf8(getString(message,L"nickname",L"meow-0000"));
        config.channel=wideToUtf8(getString(message,L"channel",L"#meowprotocol"));
        config.account=wideToUtf8(getString(message,L"account"));
        config.password=wideToUtf8(getString(message,L"password"));
        if(config.account.size()>64)config.account.resize(64);
        if(config.password.size()>256)config.password.resize(256);
        g_irc->connect(std::move(config));
        return;
    }
    if(type==L"irc.send"){
        if(g_irc)g_irc->sendChat(wideToUtf8(getString(message,L"channel",L"#meowprotocol")),wideToUtf8(getString(message,L"text")));
        return;
    }
    if(type==L"irc.disconnect"){
        if(g_irc)g_irc->disconnect();
        return;
    }
    if(type==L"speak.text"){
        auto text=getString(message,L"text");
        if(text.size()>2000)text.resize(2000);
        if(text.empty())return;
        std::thread([text]{
            if(FAILED(CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED)))return;
            ISpVoice* voice=nullptr;
            if(SUCCEEDED(CoCreateInstance(CLSID_SpVoice,nullptr,CLSCTX_ALL,IID_ISpVoice,reinterpret_cast<void**>(&voice)))&&voice){
                voice->Speak(text.c_str(),SPF_ASYNC,nullptr);
                voice->WaitUntilDone(30000);
                voice->Release();
            }
            CoUninitialize();
        }).detach();
        return;
    }
    if(type==L"profile.update"){
        g_state.nickname=cleanProfileText(getString(message,L"nickname"),16,L"喵友");
        g_state.signature=cleanProfileText(getString(message,L"signature"),40);
        g_state.saveAll();pushState();toast(L"个人档案已保存");return;
    }
    if(type==L"community.accept"){g_state.communityAccepted=true;g_state.saveAll();pushState();return;}
    if(type==L"cipher.community.encrypt"){
        const auto text=getString(message,L"text");
        if(!g_state.communityAccepted){toast(L"请先确认社区公约");return;}
        auto lower=text;std::transform(lower.begin(),lower.end(),lower.begin(),towlower);
        bool unsafe=false;for(wchar_t c:text)if((c<0x20&&c!=L'\n'&&c!=L'\r')||c==0x7f||(c>=0x202a&&c<=0x202e)||(c>=0x2066&&c<=0x2069))unsafe=true;
        for(const auto* token:{L"javascript:",L"file:",L"data:",L"vbscript:",L"mp1:",L"mpc1"})if(lower.find(token)!=std::wstring::npos)unsafe=true;
        if(unsafe){toast(L"社区消息包含控制字符、危险链接或嵌套协议");return;}
        if(meow::Engine::codePointCount(text)>200||wideToUtf8(text).size()>1024){toast(L"社区消息超过 200 字或 1 KiB 限制");return;}
        const auto result=communityEncode(text);g_state.unlock(L"turing_cat");g_state.saveAll();pushState();
        postJson(L"{\"type\":\"cipher.result\",\"payload\":{\"text\":\""+meow::jsonEscape(result)+L"\",\"mode\":\"community\"}}");return;
    }
    if(type==L"cipher.community.decrypt"){
        const auto text=getString(message,L"text");if(text.size()>16384){toast(L"社区密文超过安全限制");return;}
        const auto result=communityDecode(text);if(result.empty()&&!text.empty()){toast(L"这不是有效的社区密电 v1");return;}
        if(meow::Engine::codePointCount(result)>500||wideToUtf8(result).size()>2048){toast(L"社区明文超过安全限制");return;}
        postJson(L"{\"type\":\"cipher.result\",\"payload\":{\"text\":\""+meow::jsonEscape(result)+L"\",\"mode\":\"community\"}}");return;
    }
    if(type==L"cipher.private.unavailable"){toast(L"私人密电需要 Argon2id 模块，当前构建未启用，未使用不安全替代方案");return;}
    if(type==L"integration.update"){
        if(hasKey(message,L"enabled")){g_state.globalEnabled=getBool(message,L"enabled",true);g_state.integrationEnabled=g_state.globalEnabled;}if(hasKey(message,L"paused"))g_state.paused=getBool(message,L"paused");if(hasKey(message,L"programmingMode"))g_state.programmingMode=getBool(message,L"programmingMode");g_state.saveAll();pushState();return;
    }
    if(type==L"safety.update"){
        g_state.protectCode=getBool(message,L"code",true);g_state.protectSpecial=getBool(message,L"special",true);g_state.style.safetyEnabled=g_state.protectCode||g_state.protectSpecial;g_state.style.avoidDuplicates=getBool(message,L"dedupe",true);g_state.saveAll();pushState();return;
    }
    if(type==L"settings.update"){
        g_state.closeToTray=getBool(message,L"closeToTray",true);const bool startup=getBool(message,L"startup");if(startup!=g_state.startWithWindows)updateStartup(startup);g_state.startWithWindows=startup;g_state.reducedMotion=getBool(message,L"reducedMotion");g_state.saveAll();pushState();return;
    }
    if(type==L"notepad.launch"){ShellExecuteW(g_window,L"open",L"notepad.exe",nullptr,nullptr,SW_SHOWNORMAL);return;}
    if(type==L"open.url"){
        const auto url=getString(message,L"url");
        if(url.rfind(L"https://",0)==0)ShellExecuteW(g_window,L"open",url.c_str(),nullptr,nullptr,SW_SHOWNORMAL);
        return;
    }
    if(type==L"clipboard.set"){if(setClipboardText(getString(message,L"text")))toast(L"结果已复制到剪贴板");return;}
    if(type==L"window.minimize"){ShowWindow(g_window,SW_MINIMIZE);return;}
    if(type==L"window.maximize"){ShowWindow(g_window,IsZoomed(g_window)?SW_RESTORE:SW_MAXIMIZE);return;}
    if(type==L"window.drag"){ReleaseCapture();SendMessageW(g_window,WM_NCLBUTTONDOWN,HTCAPTION,0);return;}
    if(type==L"window.close"){PostMessageW(g_window,WM_CLOSE,0,0);return;}
    if(type==L"app.exit"){g_quitting=true;DestroyWindow(g_window);return;}
}

void resizeWebView() { if(g_controller){RECT bounds{};GetClientRect(g_window,&bounds);g_controller->put_Bounds(bounds);} }

void initializeWebView() {
    if(g_webviewInitializing||g_controller)return;
    g_webviewInitializing=true;
    const std::wstring data=g_state.dataDirectory()+L"\\webview";
    HRESULT hr=CreateCoreWebView2EnvironmentWithOptions(nullptr,data.c_str(),nullptr,
        Callback<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler>([](HRESULT result,ICoreWebView2Environment* environment)->HRESULT{
            if(FAILED(result)||!environment){g_webviewInitializing=false;MessageBoxW(g_window,L"未检测到 Microsoft Edge WebView2 Runtime。请安装离线运行时后重试。",L"喵化协议",MB_ICONERROR);return result;}
            HRESULT created=environment->CreateCoreWebView2Controller(g_window,Callback<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler>([](HRESULT controllerResult,ICoreWebView2Controller* controller)->HRESULT{
                g_webviewInitializing=false;
                if(FAILED(controllerResult)||!controller){PostMessageW(g_window,WM_APP+14,0,0);return S_OK;}g_controller=controller;g_controller->get_CoreWebView2(&g_webview);if(!g_webview){PostMessageW(g_window,WM_APP+14,0,0);return S_OK;}resizeWebView();
                ComPtr<ICoreWebView2Settings> settings;g_webview->get_Settings(&settings);settings->put_AreDefaultContextMenusEnabled(FALSE);settings->put_AreDevToolsEnabled(FALSE);settings->put_IsStatusBarEnabled(FALSE);
                g_webview->add_WebMessageReceived(Callback<ICoreWebView2WebMessageReceivedEventHandler>([](ICoreWebView2*,ICoreWebView2WebMessageReceivedEventArgs* args)->HRESULT{LPWSTR source=nullptr;args->get_Source(&source);bool trusted=source && std::wstring_view(source)==L"about:blank";CoTaskMemFree(source);if(!trusted)return S_OK;LPWSTR raw=nullptr;if(SUCCEEDED(args->TryGetWebMessageAsString(&raw))&&raw){handleMessage(raw);CoTaskMemFree(raw);}return S_OK;}).Get(),nullptr);
                g_webview->add_NavigationCompleted(Callback<ICoreWebView2NavigationCompletedEventHandler>([](ICoreWebView2*,ICoreWebView2NavigationCompletedEventArgs* args)->HRESULT{BOOL ok=FALSE;args->get_IsSuccess(&ok);g_webviewReady=ok!=FALSE;if(!ok)PostMessageW(g_window,WM_APP+14,0,0);return S_OK;}).Get(),nullptr);
                g_webview->add_ProcessFailed(Callback<ICoreWebView2ProcessFailedEventHandler>([](ICoreWebView2*,ICoreWebView2ProcessFailedEventArgs*)->HRESULT{PostMessageW(g_window,WM_APP+14,0,0);return S_OK;}).Get(),nullptr);
                if(FAILED(g_webview->NavigateToString(loadWebApp().c_str())))PostMessageW(g_window,WM_APP+14,0,0);return S_OK;
            }).Get());
            if(FAILED(created)){g_webviewInitializing=false;PostMessageW(g_window,WM_APP+14,0,0);}return S_OK;
        }).Get());
    if(FAILED(hr)){g_webviewInitializing=false;MessageBoxW(g_window,L"WebView2 初始化失败。请确认系统已安装 Microsoft Edge WebView2 Runtime。",L"喵化协议",MB_ICONERROR);}
}

LRESULT CALLBACK windowProc(HWND window,UINT message,WPARAM wParam,LPARAM lParam){
    switch(message){
    case WM_CREATE:{g_window=window;const DWM_WINDOW_CORNER_PREFERENCE corner=DWMWCP_ROUND;DwmSetWindowAttribute(window,DWMWA_WINDOW_CORNER_PREFERENCE,&corner,sizeof(corner));HICON appIcon=LoadIconW(g_instance,MAKEINTRESOURCEW(1));SendMessageW(window,WM_SETICON,ICON_BIG,reinterpret_cast<LPARAM>(appIcon));SendMessageW(window,WM_SETICON,ICON_SMALL,reinterpret_cast<LPARAM>(appIcon));addTrayIcon();SetTimer(window,kPilotTimer,55,nullptr);return 0;}
    case WM_NCCALCSIZE:if(wParam)return 0;return DefWindowProcW(window,message,wParam,lParam);
    case WM_NCHITTEST:{
        POINT point{GET_X_LPARAM(lParam),GET_Y_LPARAM(lParam)};RECT rect{};GetWindowRect(window,&rect);const int border=8;
        const bool left=point.x<rect.left+border,right=point.x>=rect.right-border,top=point.y<rect.top+border,bottom=point.y>=rect.bottom-border;
        if(top&&left)return HTTOPLEFT;if(top&&right)return HTTOPRIGHT;if(bottom&&left)return HTBOTTOMLEFT;if(bottom&&right)return HTBOTTOMRIGHT;
        if(left)return HTLEFT;if(right)return HTRIGHT;if(top)return HTTOP;if(bottom)return HTBOTTOM;return HTCLIENT;}
    case WM_SIZE:resizeWebView();return 0;
    case WM_APP+14:g_webviewReady=false;if(g_controller)g_controller->Close();g_webview.Reset();g_controller.Reset();SetTimer(window,99,3000,nullptr);return 0;
    case WM_APP+17:{std::unique_ptr<std::wstring> result(reinterpret_cast<std::wstring*>(lParam));postJson(*result);return 0;}
    case WM_APP+15:showMainWindow();return 0;
    case WM_APP+16:MessageBoxW(window,(L"输入法服务启动或词库部署失败，错误码 "+std::to_wstring(wParam)).c_str(),L"喵化输入法",MB_ICONERROR);return 0;
    case WM_GETMINMAXINFO:{auto* info=reinterpret_cast<MINMAXINFO*>(lParam);info->ptMinTrackSize={820,620};return 0;}
    case WM_TIMER:
        {
            if(wParam==99){KillTimer(window,99);if(IsWindowVisible(window)&&!g_webviewInitializing)initializeWebView();return 0;}
            static ULONGLONG lastSync=0;
            if(GetTickCount64()-lastSync>1000){
                meow::StateLock lock;if(lock){
                    auto before=g_state.stateJson(g_pilot.status(),g_pilot.diagnostic());g_state.load();lastSync=GetTickCount64();
                    if(before!=g_state.stateJson(g_pilot.status(),g_pilot.diagnostic()))pushState();
                }
            }
        }
        if(g_undoPending){
            if(GetTickCount64()-g_undoRequested>2000){g_undoPending=false;toast(L"撤回快捷键等待超时");}
            else if(GetAsyncKeyState(VK_CONTROL)>=0&&GetAsyncKeyState(VK_MENU)>=0&&GetAsyncKeyState(VK_F8)>=0){g_undoPending=false;SendMessageW(window,WM_HOTKEY,5,0);}
            return 0;
        }
        if(!basicAllowed()){g_pilot.reset();return 0;}
        if(wParam==kPilotTimer&&g_state.inputMode!=meow::InputMode::Off&&g_state.globalEnabled&&g_state.integrationEnabled&&!g_state.paused&&!g_state.programmingMode){auto result=g_pilot.tick(g_state.style,g_engine);if(result){
            if(result->convertedSentences>0)g_beforeConversion=g_state;
            g_state.record(*result);
            if(result->convertedSentences>0){g_afterConversion=g_state;g_undoHistoryId=g_history.add(L"文本应用",L"basic",g_pilot.lastBefore(),g_pilot.lastAfter());}
            g_state.saveAll();pushState();
        }if(g_lastIntegrationStatus!=g_pilot.status()||g_lastDiagnostic!=g_pilot.diagnostic()){g_lastIntegrationStatus=g_pilot.status();g_lastDiagnostic=g_pilot.diagnostic();pushState();}}return 0;
    case WM_HOTKEY:
        if(wParam==4){g_undoPending=true;g_undoRequested=GetTickCount64();return 0;}
        if(wParam==5){if(g_pilot.undo()){
            if(g_beforeConversion&&g_afterConversion){
                const auto& b=*g_beforeConversion;const auto& a=*g_afterConversion;
                auto subtract=[](uint64_t& value,uint64_t delta){value=value>=delta?value-delta:0;};
                subtract(g_state.conversions,a.conversions-b.conversions);subtract(g_state.generatedSuffixes,a.generatedSuffixes-b.generatedSuffixes);
                subtract(g_state.turingMeows,a.turingMeows-b.turingMeows);subtract(g_state.turingConversions,a.turingConversions-b.turingConversions);
                subtract(g_state.vonConversions,a.vonConversions-b.vonConversions);subtract(g_state.neutralConversions,a.neutralConversions-b.neutralConversions);
                subtract(g_state.exploration,a.neutralConversions-b.neutralConversions);
                g_state.hair=std::min(100000,g_state.hair+b.hair-a.hair);
                g_state.meowPower=std::max(0,g_state.meowPower-(a.meowPower-b.meowPower));
            }
            g_beforeConversion.reset();g_afterConversion.reset();g_history.markUndone(g_undoHistoryId);
            g_state.unlock(L"timely_undo");g_state.saveAll();pushState();toast(L"已安全撤回最近一次转换，统计已修正");
        }else toast(L"目标或正文已变化，无法安全撤回");return 0;}
        if(wParam==1&&!g_state.paused)convertClipboard();else if(wParam==2){g_state.paused=!g_state.paused;g_state.saveAll();pushState();toast(g_state.paused?L"自动转换已暂停":L"自动转换已恢复");}else if(wParam==3){g_quitting=true;DestroyWindow(window);}return 0;
    case kIrcMessage:
        {
            std::unique_ptr<std::string> event(reinterpret_cast<std::string*>(lParam));
            if(event&&g_webview)postJson(utf8ToWide(event->data(),static_cast<int>(event->size())));
            return 0;
        }
    case kTrayMessage:
        if(lParam==WM_LBUTTONDBLCLK)showMainWindow();else if(lParam==WM_RBUTTONUP)showTrayMenu();return 0;
    case WM_CLOSE:
        if(!g_quitting&&g_state.closeToTray){ShowWindow(window,SW_HIDE);toast(L"喵化协议仍在托盘后台运行");return 0;}DestroyWindow(window);return 0;
    case WM_DESTROY:
        g_state.saveAll();KillTimer(window,kPilotTimer);UnregisterHotKey(window,1);UnregisterHotKey(window,2);UnregisterHotKey(window,3);removeTrayIcon();if(g_irc){g_irc->disconnect();g_irc.reset();}g_controller.Reset();g_webview.Reset();PostQuitMessage(0);return 0;
    default:return DefWindowProcW(window,message,wParam,lParam);
    }
}
} // namespace

int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR commandLine,int show){
    g_instance=instance;SetCurrentProcessExplicitAppUserModelID(L"DreamWalk.MeowProtocol");HANDLE mutex=CreateMutexW(nullptr,TRUE,L"Local\\DreamWalk.MeowProtocol.Modern.v01");
    if(mutex&&GetLastError()==ERROR_ALREADY_EXISTS){if(!wcsstr(commandLine,L"--background")){if(HWND existing=FindWindowW(L"MeowProtocolModernWindow",nullptr))PostMessageW(existing,WM_APP+15,0,0);}CloseHandle(mutex);return 0;}
    CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);g_state.load();g_history.open(g_state.dataDirectory());g_pilot.setAdapterPath(extractNotepadAdapter());
    WNDCLASSEXW wc{sizeof(wc)};wc.hInstance=instance;wc.lpfnWndProc=windowProc;wc.lpszClassName=L"MeowProtocolModernWindow";wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);wc.hIcon=LoadIconW(instance,MAKEINTRESOURCEW(1));wc.hIconSm=wc.hIcon;RegisterClassExW(&wc);
    g_window=CreateWindowExW(0,wc.lpszClassName,L"喵化协议 · Meow Protocol",WS_POPUP|WS_THICKFRAME|WS_MINIMIZEBOX|WS_MAXIMIZEBOX|WS_SYSMENU,CW_USEDEFAULT,CW_USEDEFAULT,1180,790,nullptr,nullptr,instance,nullptr);
    if(!g_window){if(mutex)CloseHandle(mutex);CoUninitialize();return 1;}
    requestInputService(g_window);
    RegisterHotKey(g_window,1,MOD_CONTROL|MOD_ALT|MOD_NOREPEAT,VK_F9);RegisterHotKey(g_window,2,MOD_CONTROL|MOD_ALT|MOD_NOREPEAT,VK_F10);RegisterHotKey(g_window,3,MOD_CONTROL|MOD_ALT|MOD_NOREPEAT,VK_F11);
    RegisterHotKey(g_window,4,MOD_CONTROL|MOD_ALT|MOD_NOREPEAT,VK_F8);
    if(wcsstr(commandLine,L"--background")==nullptr){ShowWindow(g_window,show);initializeWebView();}
    MSG msg{};while(GetMessageW(&msg,nullptr,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);}if(mutex)CloseHandle(mutex);CoUninitialize();return int(msg.wParam);
}
