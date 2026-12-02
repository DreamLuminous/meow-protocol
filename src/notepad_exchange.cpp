#include "notepad_exchange.hpp"

#include <appmodel.h>
#include <cwchar>
#include <iterator>
#include <algorithm>
#include <string>
#include <cwctype>

namespace meow::notepad {
namespace {
bool isClass(HWND window, const wchar_t* expected) {
    wchar_t name[64]{};
    return GetClassNameW(window, name, int(std::size(name))) && _wcsicmp(name, expected) == 0;
}

bool officialImage(DWORD pid, Editor kind) {
    HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!process) return false;
    wchar_t image[MAX_PATH]{};
    DWORD length = MAX_PATH;
    if (kind == Editor::Store) {
        UINT32 size = MAX_PATH;
        const LONG status = GetPackageFamilyName(process, &size, image);
        CloseHandle(process);
        return status == ERROR_SUCCESS && _wcsicmp(image, L"Microsoft.WindowsNotepad_8wekyb3d8bbwe") == 0;
    }
    const bool read = QueryFullProcessImageNameW(process, 0, image, &length) != FALSE;
    CloseHandle(process);
    if (!read) return false;
    wchar_t path[MAX_PATH]{};
    auto size = GetSystemDirectoryW(path, MAX_PATH);
    const wchar_t name[] = L"\\notepad.exe";
    if (size && size + std::size(name) <= MAX_PATH) { wcscat_s(path, name); if (_wcsicmp(path, image) == 0) return true; }
    size = GetWindowsDirectoryW(path, MAX_PATH);
    if (!size || size + std::size(name) > MAX_PATH) return false;
    wcscat_s(path, name);
    return _wcsicmp(path, image) == 0;
}
} // namespace

std::optional<Target> focusedTarget() {
    HWND top = GetForegroundWindow();
    if (!top) return {};
    DWORD process = 0;
    const DWORD thread = GetWindowThreadProcessId(top, &process);
    if(process==GetCurrentProcessId()) {
        // This helper also runs in the target process; the main app is identified by its class below.
        if(isClass(top,L"MeowProtocolModernWindow"))return {};
    }
    HANDLE processHandle=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,process);
    if(!processHandle)return {};
    wchar_t image[32768]{};DWORD imageLength=32768;
    bool pathRead=QueryFullProcessImageNameW(processHandle,0,image,&imageLength)!=FALSE;
    CloseHandle(processHandle);if(!pathRead)return {};
    std::wstring path(image);std::transform(path.begin(),path.end(),path.begin(),towlower);
    const auto slash=path.find_last_of(L"\\/");const auto exe=path.substr(slash==std::wstring::npos?0:slash+1);
    for(const auto* blocked:{L"code.exe",L"devenv.exe",L"cmd.exe",L"powershell.exe",L"pwsh.exe",L"windowsterminal.exe",L"conhost.exe",L"ssms.exe",L"dbeaver.exe",L"datagrip64.exe",L"idea64.exe",L"pycharm64.exe",L"clion64.exe",L"rider64.exe",L"meow.exe"})
        if(exe==blocked)return {};
    GUITHREADINFO info{sizeof(info)};
    if (!thread || !GetGUIThreadInfo(thread, &info) || info.hwndActive != top ||
        (info.flags & (GUI_INMENUMODE | GUI_INMOVESIZE | GUI_POPUPMENUMODE | GUI_SYSTEMMENUMODE))) return {};
    HWND edit = info.hwndFocus;
    if (!edit || !IsWindowUnicode(edit) || !IsChild(top, edit) || !IsWindowEnabled(edit)) return {};
    Editor kind;
    if (isClass(edit, L"RichEditD2DPT")) kind = Editor::Store;
    else if (isClass(edit, L"Edit")) kind = Editor::Classic;
    else if (isClass(edit,L"RICHEDIT50W")||isClass(edit,L"RichEdit20W")||isClass(edit,L"RichEdit60W")) kind=Editor::Store;
    else return {};
    const auto style = GetWindowLongPtrW(edit, GWL_STYLE);
    if ((kind == Editor::Classic && !(style & ES_MULTILINE)) || (style & (ES_PASSWORD | ES_READONLY))) return {};
    DWORD editProcess = 0;
    const DWORD editThread = GetWindowThreadProcessId(edit, &editProcess);
    if (!editThread || editProcess != process) return {};
    if(isClass(top,L"Notepad")&&!officialImage(process,kind))return {};
    return Target{edit, editThread, process, kind};
}

bool editorFocused(const Target& target) {
    GUITHREADINFO info{sizeof(info)};
    return GetGUIThreadInfo(target.thread, &info) && info.hwndFocus == target.edit && IsChild(GetForegroundWindow(), target.edit);
}

bool busyModifiers() {
    for (int key : {VK_LBUTTON, VK_RBUTTON, VK_CONTROL, VK_MENU, VK_SHIFT, VK_LWIN, VK_RWIN})
        if (GetAsyncKeyState(key) < 0) return true;
    return false;
}

UINT message() {
    static const UINT value = RegisterWindowMessageW(L"DreamWalk.MeowProtocol.Modern.External.v1");
    return value;
}

void mappingName(wchar_t (&name)[120], WPARAM token, LPARAM process) {
    swprintf_s(name, L"Local\\DreamWalk.MeowProtocol.Modern.%08lx.%016llx", DWORD(process), static_cast<unsigned long long>(token));
}
} // namespace meow::notepad
