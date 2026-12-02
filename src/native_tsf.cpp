#include "integrated_input.hpp"
#include "app_state.hpp"
#include "replacement_history.hpp"
#include "state_lock.hpp"
#include <msctf.h>
#include <initguid.h>
#include <inputscope.h>
#include <wrl/client.h>
#include <filesystem>
#include <atomic>
#include <algorithm>
#include <memory>
using Microsoft::WRL::ComPtr;
namespace {
// Distinct identity: this service does not register as Weasel.
const CLSID serviceId={0x1c62d90e,0x6a15,0x4d18,{0xa2,0x93,0x21,0x15,0x63,0xb9,0x15,0x2a}};
const GUID profileId={0x56f2b70a,0x34f6,0x4bb7,{0xaa,0x17,0x84,0x0c,0x4e,0x9b,0x71,0x01}};
HINSTANCE instance{};std::atomic<long> objects{0};
struct UndoState {ComPtr<ITfContext> context;ComPtr<ITfRange> range;std::wstring before,after,recordId;ULONGLONG time=0;meow::Result conversion;meow::Faction faction=meow::Faction::Neutral;};
std::wstring modulePath(){wchar_t p[32768]{};GetModuleFileNameW(instance,p,32768);return p;}
bool blocked(){
 wchar_t path[32768]{};GetModuleFileNameW(nullptr,path,32768);auto exe=std::filesystem::path(path).filename().wstring();
 std::transform(exe.begin(),exe.end(),exe.begin(),towlower);
 for(auto name:{L"meow.exe",L"meow-ime-setup.exe",L"code.exe",L"devenv.exe",L"cmd.exe",L"powershell.exe",L"pwsh.exe",L"windowsterminal.exe",L"ssms.exe",L"dbeaver.exe",L"datagrip64.exe",L"idea64.exe",L"pycharm64.exe"})if(exe==name)return true;
 return false;
}
class ScopeCheck final:public ITfEditSession {
 LONG refs_=1;ComPtr<ITfContext> context_;
public:
 bool allowed=false;
 ScopeCheck(ITfContext* context):context_(context){}
 HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id,void** out)override{if(!out)return E_POINTER;*out=nullptr;if(id==IID_IUnknown||id==IID_ITfEditSession){*out=this;AddRef();return S_OK;}return E_NOINTERFACE;}
 ULONG STDMETHODCALLTYPE AddRef()override{return InterlockedIncrement(&refs_);}
 ULONG STDMETHODCALLTYPE Release()override{auto n=InterlockedDecrement(&refs_);if(!n)delete this;return n;}
 HRESULT STDMETHODCALLTYPE DoEditSession(TfEditCookie cookie)override{
  TF_SELECTION selection{};ULONG count=0;if(FAILED(context_->GetSelection(cookie,TF_DEFAULT_SELECTION,1,&selection,&count))||!count)return E_FAIL;
  ComPtr<ITfRange> range;range.Attach(selection.range);BOOL empty=FALSE;if(FAILED(range->IsEmpty(cookie,&empty))||!empty)return S_OK;
  ComPtr<ITfProperty> property;if(FAILED(context_->GetProperty(GUID_PROP_INPUTSCOPE,&property)))return S_OK;
  VARIANT value;VariantInit(&value);auto hr=property->GetValue(cookie,range.Get(),&value);
  if(SUCCEEDED(hr)){allowed=true;if(value.vt==VT_UNKNOWN&&value.punkVal){
   ComPtr<ITfInputScope> scope;if(FAILED(value.punkVal->QueryInterface(IID_PPV_ARGS(&scope))))allowed=false;
   else{InputScope* scopes=nullptr;UINT n=0;if(FAILED(scope->GetInputScopes(&scopes,&n)))allowed=false;else{for(UINT i=0;i<n;++i)if(scopes[i]==IS_PASSWORD)allowed=false;CoTaskMemFree(scopes);}}
  }}VariantClear(&value);return hr;
 }
};
class Insert final:public ITfEditSession {
 LONG refs_=1;ComPtr<ITfContext> context_;std::wstring text_;
 std::wstring original_;std::shared_ptr<UndoState> undo_;
 meow::Result conversion_;meow::Faction faction_;
public:
 Insert(ITfContext* context,std::wstring text,std::wstring original,std::shared_ptr<UndoState> undo,const meow::Result& conversion,meow::Faction faction):context_(context),text_(std::move(text)),original_(std::move(original)),undo_(std::move(undo)),conversion_(conversion),faction_(faction){++objects;}
 ~Insert(){--objects;}
 HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id,void** out)override{if(!out)return E_POINTER;*out=nullptr;if(id==IID_IUnknown||id==IID_ITfEditSession){*out=this;AddRef();return S_OK;}return E_NOINTERFACE;}
 ULONG STDMETHODCALLTYPE AddRef()override{return InterlockedIncrement(&refs_);}
 ULONG STDMETHODCALLTYPE Release()override{auto n=InterlockedDecrement(&refs_);if(!n)delete this;return n;}
 HRESULT STDMETHODCALLTYPE DoEditSession(TfEditCookie cookie)override{
  TF_SELECTION selection{};ULONG fetched=0;if(FAILED(context_->GetSelection(cookie,TF_DEFAULT_SELECTION,1,&selection,&fetched))||!fetched)return E_FAIL;
  ComPtr<ITfRange> range;range.Attach(selection.range);
  ComPtr<ITfProperty> property;
  if(SUCCEEDED(context_->GetProperty(GUID_PROP_INPUTSCOPE,&property))){
   VARIANT value;VariantInit(&value);
   if(SUCCEEDED(property->GetValue(cookie,range.Get(),&value))&&value.vt==VT_UNKNOWN&&value.punkVal){
    ComPtr<ITfInputScope> scope;
    if(SUCCEEDED(value.punkVal->QueryInterface(IID_PPV_ARGS(&scope)))){
     InputScope* scopes=nullptr;UINT count=0;
     if(SUCCEEDED(scope->GetInputScopes(&scopes,&count))){bool secret=false;for(UINT i=0;i<count;++i)if(scopes[i]==IS_PASSWORD)secret=true;CoTaskMemFree(scopes);if(secret){VariantClear(&value);return E_ACCESSDENIED;}}
    }
   }VariantClear(&value);
  }
  ComPtr<ITfInsertAtSelection> insert;if(FAILED(context_.As(&insert)))return E_NOINTERFACE;
  ComPtr<ITfRange> committed;auto hr=insert->InsertTextAtSelection(cookie,0,text_.c_str(),LONG(text_.size()),&committed);
  if(SUCCEEDED(hr)&&committed){
   if(text_!=original_){
    undo_->context=context_;committed->Clone(&undo_->range);undo_->before=original_;undo_->after=text_;undo_->time=GetTickCount64();undo_->conversion=conversion_;undo_->faction=faction_;undo_->recordId.clear();
    meow::StateLock lock;if(lock){
     meow::AppState state;state.load();auto active=state.faction;state.faction=faction_;state.record(conversion_);state.faction=active;state.saveAll();
     meow::ReplacementHistory history;history.open(state.dataDirectory());wchar_t executable[32768]{};GetModuleFileNameW(nullptr,executable,32768);
     undo_->recordId=history.add(std::filesystem::path(executable).filename().wstring(),L"ime",original_,text_);
    }
   }
   committed->Collapse(cookie,TF_ANCHOR_END);TF_SELECTION caret{committed.Get(),{TF_AE_NONE,FALSE}};context_->SetSelection(cookie,1,&caret);
  }return hr;
 }
};
class UndoEdit final:public ITfEditSession{
 LONG refs_=1;std::shared_ptr<UndoState> undo_;
public:
 explicit UndoEdit(std::shared_ptr<UndoState> undo):undo_(std::move(undo)){++objects;}~UndoEdit(){--objects;}
 HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id,void** out)override{if(!out)return E_POINTER;*out=nullptr;if(id==IID_IUnknown||id==IID_ITfEditSession){*out=this;AddRef();return S_OK;}return E_NOINTERFACE;}
 ULONG STDMETHODCALLTYPE AddRef()override{return InterlockedIncrement(&refs_);}ULONG STDMETHODCALLTYPE Release()override{auto n=InterlockedDecrement(&refs_);if(!n)delete this;return n;}
 HRESULT STDMETHODCALLTYPE DoEditSession(TfEditCookie cookie)override{
  if(!undo_->context||!undo_->range||GetTickCount64()-undo_->time>300000)return E_FAIL;
  TF_SELECTION selected{};ULONG n=0;if(FAILED(undo_->context->GetSelection(cookie,TF_DEFAULT_SELECTION,1,&selected,&n))||!n)return E_FAIL;
  ComPtr<ITfRange> caret;caret.Attach(selected.range);BOOL empty=FALSE;LONG compare=1;
  if(FAILED(caret->IsEmpty(cookie,&empty))||!empty||FAILED(caret->CompareStart(cookie,undo_->range.Get(),TF_ANCHOR_END,&compare))||compare!=0)return E_FAIL;
  std::wstring current(undo_->after.size()+1,L'\0');ULONG copied=0;
  if(FAILED(undo_->range->GetText(cookie,0,current.data(),ULONG(current.size()),&copied)))return E_FAIL;
  current.resize(copied);if(current!=undo_->after)return E_FAIL;
  auto result=undo_->range->SetText(cookie,TF_ST_CORRECTION,undo_->before.c_str(),LONG(undo_->before.size()));
  if(SUCCEEDED(result)){
   meow::StateLock lock;if(lock){
    meow::AppState state;state.load();
    auto sub=[](uint64_t& value,uint64_t delta){value=value>=delta?value-delta:0;};
    sub(state.conversions,undo_->conversion.convertedSentences);sub(state.generatedSuffixes,undo_->conversion.generatedSuffixes);
    if(undo_->faction==meow::Faction::Turing){sub(state.turingMeows,undo_->conversion.generatedSuffixes);sub(state.turingConversions,undo_->conversion.convertedSentences);state.meowPower=std::max(0,state.meowPower-undo_->conversion.convertedSentences);}
    if(undo_->faction==meow::Faction::VonNeumann){sub(state.vonConversions,undo_->conversion.convertedSentences);state.hair=std::min(100000,state.hair+undo_->conversion.convertedSentences);}
    if(undo_->faction==meow::Faction::Neutral){sub(state.neutralConversions,undo_->conversion.convertedSentences);sub(state.exploration,undo_->conversion.convertedSentences);}
    state.unlock(L"timely_undo");state.saveAll();meow::ReplacementHistory history;history.open(state.dataDirectory());history.markUndone(undo_->recordId);
   }
   undo_->range->Collapse(cookie,TF_ANCHOR_END);TF_SELECTION position{undo_->range.Get(),{TF_AE_NONE,FALSE}};undo_->context->SetSelection(cookie,1,&position);undo_->range.Reset();undo_->context.Reset();
  }
  return result;
 }
};
class Service final:public ITfTextInputProcessorEx,public ITfKeyEventSink {
 LONG refs_=1;ComPtr<ITfThreadMgr> manager_;TfClientId client_=TF_CLIENTID_NULL;
 meow::IntegratedInput engine_;bool ready_=false;HWND popup_{};
 std::shared_ptr<UndoState> undo_=std::make_shared<UndoState>();
 int keyCode(WPARAM key){
  switch(key){case VK_BACK:return 0xff08;case VK_RETURN:return 0xff0d;case VK_ESCAPE:return 0xff1b;case VK_SPACE:return 32;case VK_LEFT:return 0xff51;case VK_UP:return 0xff52;case VK_RIGHT:return 0xff53;case VK_DOWN:return 0xff54;case VK_PRIOR:return 0xff55;case VK_NEXT:return 0xff56;}
  if(key>='A'&&key<='Z')return int(key-'A'+(GetKeyState(VK_SHIFT)<0?'A':'a'));
  if(key>='0'&&key<='9')return int(key);
  if(key==VK_OEM_PERIOD)return GetKeyState(VK_SHIFT)<0?'>':'.';
  if(key==VK_OEM_2)return GetKeyState(VK_SHIFT)<0?'?':'/';
  if(key==VK_OEM_COMMA)return ',';
  if(key==VK_OEM_1)return GetKeyState(VK_SHIFT)<0?':':';';
  return 0;
 }
 void show(const meow::InputFrame& frame){
  if(frame.preedit.empty()){if(popup_)ShowWindow(popup_,SW_HIDE);return;}
  if(!popup_)popup_=CreateWindowExW(WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW|WS_EX_TOPMOST,L"STATIC",L"",WS_POPUP|WS_BORDER|SS_LEFT,0,0,500,80,nullptr,nullptr,instance,nullptr);
  std::wstring text=frame.preedit+L"\r\n";for(size_t i=0;i<frame.candidates.size();++i){text+=std::to_wstring(i+1)+L" "+frame.candidates[i]+L"  ";if(i==8)break;}
  SetWindowTextW(popup_,text.c_str());POINT point{};GetCaretPos(&point);HWND focus=GetFocus();if(focus)ClientToScreen(focus,&point);else GetCursorPos(&point);
  SetWindowPos(popup_,HWND_TOPMOST,point.x,point.y+24,500,80,SWP_NOACTIVATE|SWP_SHOWWINDOW);
 }
public:
 Service(){++objects;}~Service(){Deactivate();if(popup_)DestroyWindow(popup_);--objects;}
 HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id,void** out)override{if(!out)return E_POINTER;*out=nullptr;
  if(id==IID_IUnknown||id==IID_ITfTextInputProcessor||id==IID_ITfTextInputProcessorEx)*out=static_cast<ITfTextInputProcessorEx*>(this);
  else if(id==IID_ITfKeyEventSink)*out=static_cast<ITfKeyEventSink*>(this);else return E_NOINTERFACE;AddRef();return S_OK;}
 ULONG STDMETHODCALLTYPE AddRef()override{return InterlockedIncrement(&refs_);}
 ULONG STDMETHODCALLTYPE Release()override{auto n=InterlockedDecrement(&refs_);if(!n)delete this;return n;}
 HRESULT STDMETHODCALLTYPE Activate(ITfThreadMgr* manager,TfClientId client)override{return ActivateEx(manager,client,0);}
 HRESULT STDMETHODCALLTYPE ActivateEx(ITfThreadMgr* manager,TfClientId client,DWORD flags)override{
  if(blocked())return S_OK;
  if(flags&(TF_TMAE_SECUREMODE|TF_TMAE_COMLESS))return E_ACCESSDENIED;
  manager_=manager;client_=client;
  auto root=std::filesystem::path(modulePath()).parent_path();meow::AppState state;
  auto user=std::filesystem::path(state.dataDirectory())/L"native-ime"/std::to_wstring(GetCurrentProcessId());
  if(!ready_)ready_=engine_.open((root/L"runtime"/L"rime.dll").wstring(),(root/L"runtime"/L"data").wstring(),user.wstring());
  if(!ready_)return E_FAIL;ComPtr<ITfKeystrokeMgr> keys;if(FAILED(manager_.As(&keys)))return E_NOINTERFACE;return keys->AdviseKeyEventSink(client,this,TRUE);
 }
 HRESULT STDMETHODCALLTYPE Deactivate()override{if(manager_){ComPtr<ITfKeystrokeMgr> keys;if(SUCCEEDED(manager_.As(&keys)))keys->UnadviseKeyEventSink(client_);manager_.Reset();}engine_.clear();if(popup_)ShowWindow(popup_,SW_HIDE);return S_OK;}
 HRESULT STDMETHODCALLTYPE OnSetFocus(BOOL focused)override{if(!focused){engine_.clear();undo_->range.Reset();undo_->context.Reset();if(popup_)ShowWindow(popup_,SW_HIDE);}return S_OK;}
 HRESULT STDMETHODCALLTYPE OnTestKeyDown(ITfContext* context,WPARAM key,LPARAM,BOOL* eaten)override{
  if(key==VK_F8&&GetKeyState(VK_CONTROL)<0&&GetKeyState(VK_MENU)<0&&undo_->range){*eaten=TRUE;return S_OK;}
  *eaten=FALSE;if(!ready_||blocked()||GetKeyState(VK_CONTROL)<0||GetKeyState(VK_MENU)<0||!keyCode(key))return S_OK;
  auto check=new ScopeCheck(context);HRESULT result=E_FAIL;
  auto request=context->RequestEditSession(client_,check,TF_ES_SYNC|TF_ES_READ,&result);
  *eaten=SUCCEEDED(request)&&SUCCEEDED(result)&&check->allowed;check->Release();if(!*eaten)engine_.clear();return S_OK;
 }
 HRESULT STDMETHODCALLTYPE OnKeyDown(ITfContext* context,WPARAM key,LPARAM,BOOL* eaten)override{
  if(key==VK_F8&&GetKeyState(VK_CONTROL)<0&&GetKeyState(VK_MENU)<0&&undo_->range){
   *eaten=TRUE;if(undo_->context.Get()!=context)return S_OK;
   auto edit=new UndoEdit(undo_);HRESULT result=E_FAIL;context->RequestEditSession(client_,edit,TF_ES_SYNC|TF_ES_READWRITE,&result);edit->Release();return S_OK;
  }
  undo_->range.Reset();undo_->context.Reset();
  *eaten=FALSE;if(!ready_||blocked()||GetKeyState(VK_CONTROL)<0||GetKeyState(VK_MENU)<0)return S_OK;
  meow::AppState state;state.load();
  bool enhance=state.globalEnabled&&!state.paused&&!state.programmingMode&&state.inputMode==meow::InputMode::Hybrid;
  wchar_t executable[32768]{};GetModuleFileNameW(nullptr,executable,32768);
  auto app=std::filesystem::path(executable).filename().wstring();std::transform(app.begin(),app.end(),app.begin(),towlower);
  std::wstring route=L"auto";
  for(const auto& rule:state.appRules){auto split=rule.find(L'|');if(split!=std::wstring::npos&&rule.substr(0,split)==app)route=rule.substr(split+1);}
  if(route==L"disabled")enhance=false;
  auto frame=engine_.key(keyCode(key),0,state.style,enhance);*eaten=frame.handled;show(frame);
  if(!frame.commit.empty()){auto edit=new Insert(context,frame.commit,frame.originalCommit,undo_,frame.conversion,state.faction);HRESULT result=E_FAIL;context->RequestEditSession(client_,edit,TF_ES_SYNC|TF_ES_READWRITE,&result);edit->Release();if(FAILED(result)){engine_.clear();*eaten=FALSE;}}
  return S_OK;
 }
 HRESULT STDMETHODCALLTYPE OnTestKeyUp(ITfContext*,WPARAM,LPARAM,BOOL* eaten)override{*eaten=FALSE;return S_OK;}
 HRESULT STDMETHODCALLTYPE OnKeyUp(ITfContext*,WPARAM,LPARAM,BOOL* eaten)override{*eaten=FALSE;return S_OK;}
 HRESULT STDMETHODCALLTYPE OnPreservedKey(ITfContext*,REFGUID,BOOL* eaten)override{*eaten=FALSE;return S_OK;}
};
class Factory final:public IClassFactory{
 LONG refs_=1;
public:
 Factory(){++objects;}~Factory(){--objects;}
 HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id,void** out)override{if(!out)return E_POINTER;*out=nullptr;if(id==IID_IUnknown||id==IID_IClassFactory){*out=this;AddRef();return S_OK;}return E_NOINTERFACE;}
 ULONG STDMETHODCALLTYPE AddRef()override{return InterlockedIncrement(&refs_);}ULONG STDMETHODCALLTYPE Release()override{auto n=InterlockedDecrement(&refs_);if(!n)delete this;return n;}
 HRESULT STDMETHODCALLTYPE CreateInstance(IUnknown* outer,REFIID id,void** out)override{if(outer)return CLASS_E_NOAGGREGATION;auto service=new Service;auto hr=service->QueryInterface(id,out);service->Release();return hr;}
 HRESULT STDMETHODCALLTYPE LockServer(BOOL lock)override{objects+=lock?1:-1;return S_OK;}
};
}
STDAPI DllGetClassObject(REFCLSID clsid,REFIID iid,void** out){if(!IsEqualCLSID(clsid,serviceId))return CLASS_E_CLASSNOTAVAILABLE;auto f=new Factory;auto hr=f->QueryInterface(iid,out);f->Release();return hr;}
STDAPI DllCanUnloadNow(){return objects==0?S_OK:S_FALSE;}
STDAPI DllUnregisterServer(){
 ComPtr<ITfInputProcessorProfiles> profiles;
 if(SUCCEEDED(CoCreateInstance(CLSID_TF_InputProcessorProfiles,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&profiles))))profiles->Unregister(serviceId);
 ComPtr<ITfCategoryMgr> categories;
 if(SUCCEEDED(CoCreateInstance(CLSID_TF_CategoryMgr,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&categories))))categories->UnregisterCategory(serviceId,GUID_TFCAT_TIP_KEYBOARD,serviceId);
 wchar_t id[40]{};StringFromGUID2(serviceId,id,40);
 const auto key=L"Software\\Classes\\CLSID\\"+std::wstring(id);
 const auto status=RegDeleteTreeW(HKEY_LOCAL_MACHINE,key.c_str());
 return status==ERROR_SUCCESS||status==ERROR_FILE_NOT_FOUND?S_OK:HRESULT_FROM_WIN32(status);
}
STDAPI DllRegisterServer(){
 wchar_t id[40]{};StringFromGUID2(serviceId,id,40);
 const auto path=L"Software\\Classes\\CLSID\\"+std::wstring(id)+L"\\InprocServer32";
 HKEY key{};auto status=RegCreateKeyExW(HKEY_LOCAL_MACHINE,path.c_str(),0,nullptr,0,KEY_SET_VALUE,nullptr,&key,nullptr);
 if(status!=ERROR_SUCCESS)return HRESULT_FROM_WIN32(status);
 const auto module=modulePath();
 status=RegSetValueExW(key,nullptr,0,REG_SZ,reinterpret_cast<const BYTE*>(module.c_str()),DWORD((module.size()+1)*2));
 const wchar_t model[]=L"Apartment";
 if(status==ERROR_SUCCESS)status=RegSetValueExW(key,L"ThreadingModel",0,REG_SZ,reinterpret_cast<const BYTE*>(model),sizeof(model));
 RegCloseKey(key);if(status!=ERROR_SUCCESS){DllUnregisterServer();return HRESULT_FROM_WIN32(status);}
 ComPtr<ITfInputProcessorProfiles> profiles;auto hr=CoCreateInstance(CLSID_TF_InputProcessorProfiles,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&profiles));
 if(SUCCEEDED(hr))hr=profiles->Register(serviceId);
 const wchar_t name[]=L"喵化协议输入法";
 if(SUCCEEDED(hr))hr=profiles->AddLanguageProfile(serviceId,0x0804,profileId,name,UINT(std::size(name)-1),module.c_str(),ULONG(module.size()),0);
 ComPtr<ITfCategoryMgr> categories;
 if(SUCCEEDED(hr))hr=CoCreateInstance(CLSID_TF_CategoryMgr,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&categories));
 if(SUCCEEDED(hr))hr=categories->RegisterCategory(serviceId,GUID_TFCAT_TIP_KEYBOARD,serviceId);
 if(FAILED(hr))DllUnregisterServer();return hr;
}
BOOL WINAPI DllMain(HINSTANCE module,DWORD reason,LPVOID){if(reason==DLL_PROCESS_ATTACH){instance=module;DisableThreadLibraryCalls(module);}return TRUE;}
