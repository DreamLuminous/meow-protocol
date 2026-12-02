#include "notepad_exchange.hpp"

#include <imm.h>
#include <msctf.h>
#include <richedit.h>
#include <string>

using namespace meow::notepad;

namespace {
template<class T> struct Com { T* value{}; ~Com(){ if(value)value->Release(); } T* operator->() const{return value;} };

std::optional<bool> tsfComposition() {
    using GetThreadManager = HRESULT(WINAPI*)(ITfThreadMgr**);
    const auto module = GetModuleHandleW(L"msctf.dll");
    if (!module) return {};
    const auto address = GetProcAddress(module, "TF_GetThreadMgr");
    if (!address) return {};
    const auto getManager = reinterpret_cast<GetThreadManager>(reinterpret_cast<void*>(address));
    Com<ITfThreadMgr> manager;
    if (FAILED(getManager(&manager.value)) || !manager.value) return {};
    Com<ITfDocumentMgr> document; Com<ITfContext> context;
    if (FAILED(manager->GetFocus(&document.value)) || !document.value || FAILED(document->GetTop(&context.value)) || !context.value) return {};
    Com<ITfContextComposition> composition;
    if (FAILED(context->QueryInterface(__uuidof(ITfContextComposition), reinterpret_cast<void**>(&composition.value)))) return {};
    Com<IEnumITfCompositionView> list;
    if (FAILED(composition->EnumCompositions(&list.value)) || !list.value) return {};
    Com<ITfCompositionView> current; ULONG count = 0;
    const auto result = list->Next(1, &current.value, &count);
    return FAILED(result) ? std::optional<bool>{} : std::optional<bool>{count != 0};
}

bool inputIsSettled(HWND edit) {
    bool immReadable = false;
    if (auto context = ImmGetContext(edit)) {
        const auto bytes = ImmGetCompositionStringW(context, GCS_COMPSTR, nullptr, 0);
        DWORD candidates = 0; ImmGetCandidateListCountW(context, &candidates); ImmReleaseContext(edit, context);
        if (bytes > 0 || candidates) return false;
        immReadable = bytes == 0 || bytes == IMM_ERROR_NODATA;
    }
    const auto tsf = tsfComposition();
    if (tsf && *tsf) return false;
    if (tsf.has_value() || immReadable) return true;
    const auto layout = GetKeyboardLayout(0);
    const auto language = PRIMARYLANGID(LOWORD(reinterpret_cast<ULONG_PTR>(layout)));
    return !ImmIsIME(layout) && language != LANG_CHINESE && language != LANG_JAPANESE && language != LANG_KOREAN;
}

std::optional<unsigned> documentLength(const Target& target) {
    LRESULT size = 0;
    if (target.kind == Editor::Store) {
        GETTEXTLENGTHEX length{GTL_PRECISE | GTL_NUMCHARS, 1200};
        size = SendMessageW(target.edit, EM_GETTEXTLENGTHEX, reinterpret_cast<WPARAM>(&length), 0);
    } else size = GetWindowTextLengthW(target.edit);
    if (size < 0 || size > indexLimit) return {};
    return unsigned(size);
}

bool readDocument(const Target& target, unsigned size, wchar_t* buffer) {
    LRESULT copied = 0;
    if (target.kind == Editor::Store) {
        GETTEXTEX text{DWORD((std::size_t(size) + 1) * sizeof(wchar_t)), GT_DEFAULT, 1200, nullptr, nullptr};
        copied = SendMessageW(target.edit, EM_GETTEXTEX, reinterpret_cast<WPARAM>(&text), reinterpret_cast<LPARAM>(buffer));
    } else copied = GetWindowTextW(target.edit, buffer, int(size + 1));
    return copied == size && documentLength(target) == size;
}

std::optional<unsigned> caretPosition(const Target& target, unsigned length) {
    if (target.kind == Editor::Store) {
        CHARRANGE range{}; SendMessageW(target.edit, EM_EXGETSEL, 0, reinterpret_cast<LPARAM>(&range));
        if (range.cpMin < 0 || range.cpMin != range.cpMax || unsigned(range.cpMin) > length) return {};
        return unsigned(range.cpMin);
    }
    DWORD start = 0, end = 0; SendMessageW(target.edit, EM_GETSEL, reinterpret_cast<WPARAM>(&start), reinterpret_cast<LPARAM>(&end));
    if (start != end || end > length) return {};
    return end;
}

void selectRange(const Target& target, unsigned start, unsigned end) {
    if (target.kind == Editor::Store) { CHARRANGE range{LONG(start), LONG(end)}; SendMessageW(target.edit, EM_EXSETSEL, 0, reinterpret_cast<LPARAM>(&range)); }
    else SendMessageW(target.edit, EM_SETSEL, start, end);
}

unsigned execute(Exchange& request, HWND edit) {
    auto target = focusedTarget();
    if (!target || target->edit != edit || target->thread != GetCurrentThreadId() || target->process != GetCurrentProcessId() || busyModifiers()) return rejected;
    if (!inputIsSettled(edit)) return composing;
    const auto length = documentLength(*target); if (!length) return rejected;
    const auto caret = caretPosition(*target, *length); if (!caret) return selectionBusy;
    if (!request.write) {
        request.size = *length; request.caret = *caret;
        if (*length > request.capacity) return needSpace;
        return readDocument(*target, *length, request.contents()) ? ready : rejected;
    }
    if (request.size != *length || request.size > request.capacity || request.caret != *caret || request.end != *caret ||
        request.start > request.end || request.replacementLength > request.replacementCapacity ||
        std::size_t(*length) - (request.end-request.start) + request.replacementLength > indexLimit) return rejected;
    if (!editorFocused(*target) || busyModifiers() || !inputIsSettled(edit) || caretPosition(*target,*length) != caret) return rejected;
    std::wstring check(std::size_t(*length)+1,L'\0');
    if (!readDocument(*target,*length,check.data()) || wmemcmp(request.contents(),check.data(),*length)) return rejected;
    if (InterlockedCompareExchange(&request.canceled,0,0)) return rejected;
    if (target->kind == Editor::Store) SendMessageW(edit, EM_STOPGROUPTYPING, 0, 0);
    selectRange(*target, request.start, request.end);
    SendMessageW(edit, EM_REPLACESEL, TRUE, reinterpret_cast<LPARAM>(request.replacement()));
    if (target->kind == Editor::Store) SendMessageW(edit, EM_STOPGROUPTYPING, 0, 0);
    const unsigned newLength = *length-(request.end-request.start)+request.replacementLength;
    const unsigned newEnd = request.start+request.replacementLength;
    check.assign(std::size_t(newLength)+1,L'\0');
    if (readDocument(*target,newLength,check.data()) && !wmemcmp(request.contents(),check.data(),request.start) &&
        !wmemcmp(request.replacement(),check.data()+request.start,request.replacementLength) &&
        !wmemcmp(request.contents()+request.end,check.data()+newEnd,*length-request.end)) return applied;
    return rejected;
}

void receive(const CWPSTRUCT& packet) {
    if (!packet.wParam || !packet.lParam || !packet.hwnd) return;
    wchar_t name[120]{}; mappingName(name, packet.wParam, packet.lParam);
    HANDLE mapping = OpenFileMappingW(FILE_MAP_READ|FILE_MAP_WRITE,FALSE,name); if(!mapping)return;
    auto* request=static_cast<Exchange*>(MapViewOfFile(mapping,FILE_MAP_WRITE,0,0,0));
    if(request){ MEMORY_BASIC_INFORMATION region{}; if(VirtualQuery(request,&region,sizeof(region)) && region.RegionSize>=sizeof(Exchange) &&
        request->bytes() && request->bytes()<=region.RegionSize && request->owner==DWORD(packet.lParam) && request->target==packet.hwnd &&
        InterlockedCompareExchange(&request->claim,1,0)==0){ try{request->result=execute(*request,packet.hwnd);}catch(...){request->result=rejected;} InterlockedExchange(&request->claim,2); }
        UnmapViewOfFile(request); }
    CloseHandle(mapping);
}
} // namespace

extern "C" __declspec(dllexport) LRESULT CALLBACK MeowNotepadHook(int code, WPARAM w, LPARAM l) {
    if(code==HC_ACTION && l){ const auto& packet=*reinterpret_cast<const CWPSTRUCT*>(l); const auto expected=message(); if(expected && packet.message==expected)receive(packet); }
    return CallNextHookEx(nullptr,code,w,l);
}
