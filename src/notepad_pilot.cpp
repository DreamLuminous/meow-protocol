#include "notepad_pilot.hpp"
#include "notepad_exchange.hpp"

#include <bcrypt.h>
#include <algorithm>
#include <memory>

namespace meow {
namespace {
using namespace notepad;

class Request {
public:
    Request(HWND edit, unsigned capacity, unsigned replacementCapacity = 0) {
        if (BCryptGenRandom(nullptr, reinterpret_cast<PUCHAR>(&token_), sizeof(token_), BCRYPT_USE_SYSTEM_PREFERRED_RNG) != 0 || !token_) return;
        const DWORD pid = GetCurrentProcessId(); wchar_t name[120]{}; mappingName(name, token_, pid);
        Exchange header{}; header.capacity=capacity; header.replacementCapacity=replacementCapacity;
        const auto bytes=header.bytes(); if(!bytes)return;
        const auto length=static_cast<std::uint64_t>(bytes);
        mapping_=CreateFileMappingW(INVALID_HANDLE_VALUE,nullptr,PAGE_READWRITE,DWORD(length>>32),DWORD(length),name);
        if(!mapping_ || GetLastError()==ERROR_ALREADY_EXISTS)return;
        data=static_cast<Exchange*>(MapViewOfFile(mapping_,FILE_MAP_WRITE,0,0,bytes));
        if(data){data->target=edit;data->owner=pid;data->capacity=capacity;data->replacementCapacity=replacementCapacity;}
    }
    ~Request(){if(data)UnmapViewOfFile(data);if(mapping_)CloseHandle(mapping_);} Request(const Request&)=delete;Request& operator=(const Request&)=delete;
    unsigned send(){if(!data||!message())return unknown;DWORD_PTR unused=0;if(!SendMessageTimeoutW(data->target,message(),token_,data->owner,SMTO_BLOCK|SMTO_ABORTIFHUNG|SMTO_ERRORONEXIT,90,&unused))InterlockedExchange(&data->canceled,1);const auto state=InterlockedCompareExchange(&data->claim,-1,0);return state==2?data->result:unknown;}
    Exchange* data{};
private: HANDLE mapping_{}; WPARAM token_{};
};

bool isSentenceEnd(wchar_t c){return c==L'。'||c==L'！'||c==L'？'||c==L'!'||c==L'?';}
bool isTrigger(wchar_t c, Cadence cadence){return isSentenceEnd(c)||(cadence!=Cadence::Normal&&(c==L'，'||c==L'、'||c==L','||c==L'；'||c==L';'||c==L'：'||c==L':'));}
bool isClosing(wchar_t c){return c==L'”'||c==L'’'||c==L'」'||c==L'』'||c==L')'||c==L'）'||c==L']'||c==L'}'||c==L'"';}

HMODULE loadAdapter(const std::wstring& configured){
    if(!configured.empty())return LoadLibraryExW(configured.c_str(),nullptr,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_SYSTEM32);
    wchar_t path[32768]{};const auto size=GetModuleFileNameW(nullptr,path,DWORD(std::size(path)));if(!size||size>=std::size(path))return nullptr;
    auto* end=wcsrchr(path,L'\\');if(!end)return nullptr;wcscpy_s(end+1,std::size(path)-(end+1-path),L"meow-notepad.dll");return LoadLibraryExW(path,nullptr,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_SYSTEM32);
}
} // namespace

NotepadPilot::~NotepadPilot(){reset();if(module_)FreeLibrary(module_);}
void NotepadPilot::reset(){if(hook_)UnhookWindowsHookEx(hook_);hook_=nullptr;edit_=nullptr;thread_=0;anchored_=false;baseline_.clear();pendingCaret_.reset();bufferCapacity_=0;status_=L"waiting";undoAfter_.clear();undoBefore_.clear();undoSentence_.clear();undoTarget_=nullptr;}

std::optional<Result> NotepadPilot::tick(const Style& style, Engine& engine){
    auto target=notepad::focusedTarget();
    if(!target){reset();diagnostic_=L"等待可安全处理的文本框获得焦点。";return{};}
    status_=L"connected";
    if(notepad::busyModifiers()){pendingCaret_.reset();diagnostic_=L"已连接，等待键盘操作结束。";return{};}
    if(target->edit!=edit_||target->thread!=thread_){
        reset();status_=L"connected";
        if(!module_)module_=loadAdapter(adapterPath_);
        if(!module_){diagnostic_=L"找不到基础适配模块 meow-notepad.dll。";return{};}
        const auto address=GetProcAddress(module_,"MeowNotepadHook");if(!address){diagnostic_=L"适配模块版本不匹配。";return{};}
        hook_=SetWindowsHookExW(WH_CALLWNDPROC,reinterpret_cast<HOOKPROC>(reinterpret_cast<void*>(address)),module_,target->thread);
        if(!hook_){diagnostic_=L"无法连接目标文本框线程，请确保两个程序权限相同。错误码 "+std::to_wstring(GetLastError());return{};}
        edit_=target->edit;thread_=target->thread;
    }
    auto probe=std::make_unique<Request>(edit_,bufferCapacity_);auto response=probe->send();
    if(response==notepad::needSpace&&probe->data){bufferCapacity_=probe->data->size; if(bufferCapacity_<=notepad::indexLimit-4096)bufferCapacity_+=4096; probe=std::make_unique<Request>(edit_,bufferCapacity_);response=probe->send();}
    if(response!=notepad::ready||!probe->data||probe->data->size>bufferCapacity_){pendingCaret_.reset();if(response==notepad::composing)diagnostic_=L"已连接，等待输入法组词结束。";else if(response==notepad::selectionBusy)diagnostic_=L"已连接，请取消选区并将光标放在句末。";else diagnostic_=L"目标文本框未响应安全适配通道。";return{};}
    const std::wstring current(probe->data->contents(),probe->data->size);const unsigned caret=probe->data->caret;
    if(!undoAfter_.empty()&&(current!=undoAfter_||caret!=undoEnd_||GetTickCount64()-undoTime_>300000)){undoAfter_.clear();undoBefore_.clear();undoSentence_.clear();}
    if(!anchored_){anchored_=true;baseline_=current;diagnostic_=L"已连接，等待输入新的句末标点。";return{};}
    if(current!=baseline_){
        pendingCaret_.reset();
        bool punctuation=false;if(caret>0&&caret<=current.size()){unsigned p=caret;while(p>0&&isClosing(current[p-1]))--p;if(p>0)punctuation=isTrigger(current[p-1],style.cadence);}
        if(punctuation){pendingCaret_=caret;stableSince_=GetTickCount64();diagnostic_=L"已检测到句末，等待文本稳定。";}else diagnostic_=L"已连接，等待完整句末标点。";
        baseline_=current;return{};
    }
    if(!pendingCaret_||*pendingCaret_!=caret)return{};
    if(GetTickCount64()-stableSince_<180)return{};
    pendingCaret_.reset();
    size_t start=caret;while(start>0){wchar_t c=current[start-1];if(c==L'\n'||c==L'\r')break;if(start<caret&&isTrigger(c,style.cadence)){break;}--start;}
    const std::wstring sentence=current.substr(start,caret-start);
    auto result=engine.convert(sentence,style);
    if(result.text==sentence){diagnostic_=result.protectedLines?L"已保护疑似代码、网址或路径。":L"本句无需变更或未命中触发概率。";return result;}
    Request update(edit_,unsigned(current.size()),unsigned(result.text.size()));if(!update.data)return{};
    auto& write=*update.data;write.write=true;write.size=unsigned(current.size());write.caret=caret;write.start=unsigned(start);write.end=caret;write.replacementLength=unsigned(result.text.size());
    std::copy(current.begin(),current.end(),write.contents());std::copy(result.text.begin(),result.text.end(),write.replacement());
    if(update.send()!=notepad::applied){diagnostic_=L"文本框状态在写回前发生变化，已安全放弃本次转换。";anchored_=false;return{};}
    undoBefore_=current;undoAfter_=current;undoAfter_.replace(start,caret-start,result.text);
    undoSentence_=sentence;undoTarget_=edit_;undoStart_=unsigned(start);undoEnd_=unsigned(start+result.text.size());undoTime_=GetTickCount64();
    baseline_=undoAfter_;status_=L"active";diagnostic_=L"最近转换已写回，Ctrl+Alt+F8可安全撤回。";return result;
}

bool NotepadPilot::undo(){
    const auto target=notepad::focusedTarget();
    if(!target||target->edit!=undoTarget_||GetTickCount64()-undoTime_>300000||undoAfter_.empty())return false;
    Request probe(target->edit,unsigned(undoAfter_.size()));
    if(probe.send()!=notepad::ready||!probe.data||probe.data->size!=undoAfter_.size()||probe.data->caret!=undoEnd_||
       std::wstring(probe.data->contents(),probe.data->size)!=undoAfter_)return false;
    Request request(target->edit,unsigned(undoAfter_.size()),unsigned(undoSentence_.size()));
    if(!request.data)return false;
    auto& write=*request.data;write.write=true;write.size=unsigned(undoAfter_.size());write.caret=undoEnd_;
    write.start=undoStart_;write.end=undoEnd_;write.replacementLength=unsigned(undoSentence_.size());
    std::copy(undoAfter_.begin(),undoAfter_.end(),write.contents());std::copy(undoSentence_.begin(),undoSentence_.end(),write.replacement());
    if(request.send()!=notepad::applied)return false;
    baseline_=undoBefore_;undoAfter_.clear();pendingCaret_.reset();diagnostic_=L"已撤回最近一次后缀转换。";return true;
}
} // namespace meow
