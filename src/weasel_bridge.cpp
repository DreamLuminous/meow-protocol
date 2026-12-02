#include "app_state.hpp"
#include "meow_core.hpp"
#include "state_lock.hpp"
#include <Windows.h>
#include <algorithm>
#include <cstdint>
#include <cwctype>
#include <mutex>
#include <string>
#include <unordered_map>

namespace {
std::mutex contextMutex;
std::unordered_map<std::string, std::wstring> contexts;
std::wstring decode(const char* value) {
    if (!value) return {};
    const int bytes = static_cast<int>(strlen(value));
    if (!bytes) return {};
    const int count = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, value, bytes, nullptr, 0);
    if (count <= 0) return {};
    std::wstring result(static_cast<size_t>(count), L'\0');
    return MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, value, bytes, result.data(), count) == count ? result : std::wstring{};
}
std::string encode(const std::wstring& value) {
    const int bytes = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, value.data(), static_cast<int>(value.size()), nullptr, 0, nullptr, nullptr);
    if (bytes <= 0) return {};
    std::string result(static_cast<size_t>(bytes), '\0');
    return WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, value.data(), static_cast<int>(value.size()), result.data(), bytes, nullptr, nullptr) == bytes ? result : std::string{};
}
bool protectedApp(const std::wstring& app) {
    for (const wchar_t* token : {L"code.exe",L"devenv.exe",L"idea64.exe",L"pycharm64.exe",L"cmd.exe",L"powershell.exe",L"pwsh.exe",L"windowsterminal.exe",L"conhost.exe",L"ssms.exe",L"dbeaver.exe"}) if (app == token) return true;
    return false;
}
bool sentenceEnd(wchar_t c,meow::Cadence cadence) { return wcschr(cadence==meow::Cadence::Normal?L"。！？!?.":L"。！？!?.,，、；;：:",c) != nullptr; }
bool hasCjk(const std::wstring& text) {
    for (wchar_t c : text) {
        if ((c >= 0x3400 && c <= 0x9fff) || (c >= 0xf900 && c <= 0xfaff) || (c >= 0x3040 && c <= 0x30ff)) return true;
    }
    return false;
}
bool hasNaturalText(const std::wstring& text) {
    if (hasCjk(text)) return true;
    for (wchar_t c : text) if ((c >= L'A' && c <= L'Z') || (c >= L'a' && c <= L'z')) return true;
    return false;
}
}

extern "C" __declspec(dllexport) int __cdecl MeowTransformCommit(
    uint64_t session, const char* application, const char* commit, char* output, int capacity) {
    try {
    if (!commit || !output || capacity <= 0) return 0;
    const std::wstring incoming = decode(commit);
    if (incoming.empty()) return 0;
    auto app = decode(application);
    if (app.empty()) return 0;
    std::transform(app.begin(), app.end(), app.begin(), [](wchar_t c) { return static_cast<wchar_t>(towlower(c)); });
    const std::string key = std::to_string(session) + ":" + encode(app);
    std::lock_guard guard(contextMutex);
    if (contexts.size() > 128) contexts.clear();
    auto& context = contexts[key];
    if (context.size() > 512) context.clear();
    if (protectedApp(app)) { context.clear(); return 0; }
    meow::StateLock lock;
    if (!lock) return 0;
    meow::AppState state;
    state.load();
    std::wstring route=L"auto";
    for (const auto& rule : state.appRules) {
        const auto divider = rule.find(L'|');
        if (divider != std::wstring::npos && rule.substr(0, divider) == app) route = rule.substr(divider + 1);
    }
    const bool enabled = state.globalEnabled && !state.paused && !state.programmingMode &&
        state.inputMode == meow::InputMode::Hybrid && route != L"disabled";
    if (!enabled) { context.clear(); return 0; }
    const std::wstring full = context + incoming;
    // English commits must be eligible too. Keep punctuation-only commits
    // without preceding text unchanged, and let Safety Core reject code.
    if (!hasNaturalText(full)) { context.clear(); return 0; }
    if (full.empty() || !sentenceEnd(full.back(),state.style.cadence)) {
        context = full;
        if (context.size() > 512 || incoming.find(L'\n') != std::wstring::npos) context.clear();
        return 0;
    }
    if (full.back() == L'.' && full.size() > 1 && iswdigit(full[full.size()-2])) {
        context = full;
        return 0;
    }
    context.clear();
    meow::Engine engine;
    const auto result = engine.convert(full, state.style);
    if (result.convertedSentences == 0 || result.text.rfind(full.substr(0, full.size() - incoming.size()), 0) != 0) return 0;
    const auto prefix = full.size() - incoming.size();
    const auto replacement = encode(result.text.substr(prefix));
    if (replacement.empty() || replacement.size() + 1 > static_cast<size_t>(capacity)) return 0;
    memcpy(output, replacement.c_str(), replacement.size() + 1);
    state.record(result);
    state.saveAll();
    return static_cast<int>(replacement.size());
    } catch (...) { return 0; }
}
