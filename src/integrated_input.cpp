#include "integrated_input.hpp"
#include <rime_api.h>
#include <filesystem>
#include <mutex>
namespace meow { namespace {
std::mutex runtimeMutex;
size_t runtimeUsers=0;
RimeApi* sharedApi=nullptr;
std::wstring sharedRoot,sharedUser;
std::string narrow(const std::wstring& s){if(s.empty())return {};int n=WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,s.data(),int(s.size()),nullptr,0,nullptr,nullptr);std::string out(n,0);WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,s.data(),int(s.size()),out.data(),n,nullptr,nullptr);return out;}
std::wstring wide(const char* p){if(!p||!*p)return {};int n=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,p,-1,nullptr,0);if(n<=0)return {};std::wstring out(n,0);MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,p,-1,out.data(),n);out.pop_back();return out;}
}
IntegratedInput::~IntegratedInput(){
 std::lock_guard lock(runtimeMutex);
 if(initialized_){if(session_)api_->destroy_session(session_);if(--runtimeUsers==0){api_->finalize();sharedApi=nullptr;sharedRoot.clear();sharedUser.clear();}}
 if(module_)FreeLibrary(module_);
}
bool IntegratedInput::open(const std::wstring& runtime,const std::wstring& shared,const std::wstring& user){
 std::lock_guard lock(runtimeMutex);
 if(module_)return false;std::filesystem::create_directories(user);
 module_=LoadLibraryExW(runtime.c_str(),nullptr,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_SYSTEM32);
 if(!module_)return false;
 auto get=reinterpret_cast<RimeApi*(*)()>(GetProcAddress(module_,"rime_get_api"));if(!get)return false;api_=get();
 if(!api_||!RIME_API_AVAILABLE(api_,select_schema))return false;
 auto sharedUtf8=narrow(shared),userUtf8=narrow(user);
 RIME_STRUCT(RimeTraits,traits);traits.shared_data_dir=sharedUtf8.c_str();traits.user_data_dir=userUtf8.c_str();
 traits.app_name="rime.meow";traits.distribution_name="Meow Protocol";traits.distribution_code_name="meow";traits.distribution_version="0.1";
 traits.min_log_level=2;
 if(runtimeUsers==0){
  api_->setup(&traits);api_->initialize(&traits);
  if(api_->start_maintenance(False))api_->join_maintenance_thread();
  sharedApi=api_;sharedRoot=shared;sharedUser=user;
 }else if(api_!=sharedApi||sharedRoot!=shared||sharedUser!=user)return false;
 ++runtimeUsers;initialized_=true;
 session_=api_->create_session();return session_&&api_->select_schema(session_,"luna_pinyin");
}
void IntegratedInput::clear(){std::lock_guard lock(runtimeMutex);sentence_.clear();if(initialized_&&session_)api_->clear_composition(session_);}
InputFrame IntegratedInput::key(int code,int modifiers,const Style& style,bool enhance){
 std::lock_guard lock(runtimeMutex);
 InputFrame frame;if(!session_)return frame;
 frame.handled=api_->process_key(session_,code,modifiers)!=False;
 RIME_STRUCT(RimeCommit,commit);
 if(api_->get_commit(session_,&commit)){frame.commit=wide(commit.text);api_->free_commit(&commit);}
 frame.originalCommit=frame.commit;
 if(!frame.commit.empty()){
   if(enhance){
    // Only transform this commit; previous sentence is used for safety, never recovered or replaced.
    if(sentence_.size()>4096)sentence_.clear();
    const auto context=sentence_+frame.commit;
    const auto suffix=Engine::normalizeSuffix(style.suffix);
    const bool duplicate=style.avoidDuplicates&&sentence_.size()>=suffix.size()&&sentence_.compare(sentence_.size()-suffix.size(),suffix.size(),suffix)==0;
    const bool isolatedMark=sentence_.empty()&&frame.commit.find_first_not_of(L"。！？!?") == std::wstring::npos;
    if(!duplicate&&!isolatedMark&&!Engine::looksLikeCodeOrSensitive(context)){
      frame.conversion=converter_.convert(frame.commit,style);frame.commit=frame.conversion.text;
    }
    sentence_+=frame.commit;
    if(frame.commit.find_first_of(L"。！？!?\r\n")!=std::wstring::npos)sentence_.clear();
   }else sentence_.clear();
 }
 RIME_STRUCT(RimeContext,context);
 if(api_->get_context(session_,&context)){
   frame.preedit=wide(context.composition.preedit);
   for(int i=0;i<context.menu.num_candidates;++i)frame.candidates.push_back(wide(context.menu.candidates[i].text));
   api_->free_context(&context);
 }
 return frame;
}
}
