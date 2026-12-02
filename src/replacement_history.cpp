#include "replacement_history.hpp"
#include "app_state.hpp"
#include <Windows.h>
#include <wincrypt.h>
#include <filesystem>
#include <fstream>
#include <ctime>
#include <algorithm>
#include <cstring>
namespace meow {
namespace {
void put(std::vector<BYTE>& out,const std::wstring& s){uint32_t n=uint32_t(s.size());const auto* p=reinterpret_cast<const BYTE*>(&n);out.insert(out.end(),p,p+4);p=reinterpret_cast<const BYTE*>(s.data());out.insert(out.end(),p,p+s.size()*2);}
bool get(const std::vector<BYTE>& in,size_t& pos,std::wstring& s){uint32_t n;if(pos+4>in.size())return false;memcpy(&n,in.data()+pos,4);pos+=4;if(n>65536||pos+size_t(n)*2>in.size())return false;s.resize(n);memcpy(s.data(),in.data()+pos,size_t(n)*2);pos+=size_t(n)*2;return true;}
}
void ReplacementHistory::prune(){auto now=std::time(nullptr);std::erase_if(records_,[&](const auto& r){return r.time<now-86400||r.time>now+300;});if(records_.size()>20)records_.resize(20);}
void ReplacementHistory::open(const std::wstring& directory){
 path_=directory+L"\\replacement-history.dat";records_.clear();
 std::ifstream stream(std::filesystem::path(path_),std::ios::binary);if(!stream)return;
 stream.seekg(0,std::ios::end);auto length=stream.tellg();if(length<=0||length>4*1024*1024)return;stream.seekg(0);
 std::vector<BYTE> encrypted(size_t(length),0);stream.read(reinterpret_cast<char*>(encrypted.data()),length);if(!stream)return;
 DATA_BLOB source{DWORD(encrypted.size()),encrypted.data()},plain{};
 if(!CryptUnprotectData(&source,nullptr,nullptr,nullptr,nullptr,CRYPTPROTECT_UI_FORBIDDEN,&plain))return;
 std::vector<BYTE> data(plain.pbData,plain.pbData+plain.cbData);SecureZeroMemory(plain.pbData,plain.cbData);LocalFree(plain.pbData);
 size_t pos=0;while(pos<data.size()&&records_.size()<20){ReplacementRecord r;std::wstring timestamp;
 if(!get(data,pos,r.id)||!get(data,pos,timestamp)||!get(data,pos,r.app)||!get(data,pos,r.route)||!get(data,pos,r.before)||!get(data,pos,r.after)||!get(data,pos,r.status)){records_.clear();break;}
 r.time=_wcstoi64(timestamp.c_str(),nullptr,10);records_.push_back(std::move(r));}
 SecureZeroMemory(data.data(),data.size());prune();save();
}
bool ReplacementHistory::save(){
 if(path_.empty())return false;prune();std::vector<BYTE> data;
 for(const auto& r:records_)for(const auto& value:{r.id,std::to_wstring(r.time),r.app,r.route,r.before,r.after,r.status})put(data,value);
 BYTE empty=0;DATA_BLOB source{DWORD(data.size()),data.empty()?&empty:data.data()},encrypted{};
 if(!CryptProtectData(&source,L"Meow replacement history",nullptr,nullptr,nullptr,CRYPTPROTECT_UI_FORBIDDEN,&encrypted))return false;
 std::ofstream stream(std::filesystem::path(path_+L".tmp"),std::ios::binary|std::ios::trunc);
 stream.write(reinterpret_cast<const char*>(encrypted.pbData),encrypted.cbData);stream.flush();bool ok=bool(stream);stream.close();
 LocalFree(encrypted.pbData);if(!data.empty())SecureZeroMemory(data.data(),data.size());
 return ok&&MoveFileExW((path_+L".tmp").c_str(),path_.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH);
}
std::wstring ReplacementHistory::add(const std::wstring& app,const std::wstring& route,const std::wstring& before,const std::wstring& after){
 ReplacementRecord r;r.time=std::time(nullptr);r.id=std::to_wstring(r.time)+L"-"+std::to_wstring(GetTickCount64());r.app=app;r.route=route;r.before=before;r.after=after;
 records_.insert(records_.begin(),r);save();return r.id;
}
std::wstring ReplacementHistory::list()const{
 std::wstring out=L"[";bool first=true;for(const auto& r:records_){if(r.time<std::time(nullptr)-86400)continue;if(!first)out+=L',';first=false;
 out+=L"{\"id\":\""+jsonEscape(r.id)+L"\",\"app\":\""+jsonEscape(r.app)+L"\",\"route\":\""+jsonEscape(r.route)+L"\",\"time\":"+std::to_wstring(r.time)+L",\"status\":\""+jsonEscape(r.status)+L"\"}";}return out+L"]";
}
std::wstring ReplacementHistory::reveal(const std::wstring& id)const{for(const auto& r:records_)if(r.id==id&&r.time>=std::time(nullptr)-86400)return L"{\"before\":\""+jsonEscape(r.before)+L"\",\"after\":\""+jsonEscape(r.after)+L"\"}";return L"null";}
void ReplacementHistory::remove(const std::wstring& id){std::erase_if(records_,[&](const auto& r){return r.id==id;});save();}
void ReplacementHistory::clear(){records_.clear();save();}
void ReplacementHistory::markUndone(const std::wstring& id){for(auto& r:records_)if(r.id==id)r.status=L"undone";save();}
}
