#include "private_cipher.hpp"
#include "meow_core.hpp"
#include <Windows.h>
#include <bcrypt.h>
#include <argon2.h>
#include <array>
#include <vector>
#include <algorithm>

namespace meow { namespace {
using Bytes=std::vector<unsigned char>;
std::string utf8(const std::wstring& text){
 int n=WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,text.data(),int(text.size()),nullptr,0,nullptr,nullptr);
 if(n<=0)return {};std::string s(n,0);WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,text.data(),int(text.size()),s.data(),n,nullptr,nullptr);return s;
}
bool wide(const Bytes& bytes,std::wstring& out){
 if(bytes.empty()){out.clear();return true;}
 int n=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,reinterpret_cast<const char*>(bytes.data()),int(bytes.size()),nullptr,0);
 if(n<=0)return false;out.resize(n);return MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,reinterpret_cast<const char*>(bytes.data()),int(bytes.size()),out.data(),n)==n;
}
std::wstring normalized(const std::wstring& text){
 int n=NormalizeString(NormalizationC,text.data(),int(text.size()),nullptr,0);if(n<=0)return {};
 std::wstring result(n,0);n=NormalizeString(NormalizationC,text.data(),int(text.size()),result.data(),n);if(n<=0)return {};result.resize(n);return result;
}
struct KeyMaterial {std::array<unsigned char,32> bytes{};~KeyMaterial(){SecureZeroMemory(bytes.data(),bytes.size());}};
struct Handles {BCRYPT_ALG_HANDLE algorithm{};BCRYPT_KEY_HANDLE key{};~Handles(){if(key)BCryptDestroyKey(key);if(algorithm)BCryptCloseAlgorithmProvider(algorithm,0);}};
bool derive(const std::wstring& password,const unsigned char* salt,KeyMaterial& key){
 auto normalizedPassword=normalized(password);auto p=utf8(normalizedPassword);
 bool valid=Engine::codePointCount(normalizedPassword)>=8&&Engine::codePointCount(normalizedPassword)<=64&&p.size()<=256;
 bool ok=valid&&argon2id_hash_raw(3,65536,1,p.data(),p.size(),salt,16,key.bytes.data(),key.bytes.size())==ARGON2_OK;
 if(!p.empty())SecureZeroMemory(p.data(),p.size());if(!normalizedPassword.empty())SecureZeroMemory(normalizedPassword.data(),normalizedPassword.size()*sizeof(wchar_t));return ok;
}
bool crypt(bool encrypt,const KeyMaterial& key,Bytes& packet,const Bytes& input,Bytes& output){
 Handles h;if(BCryptOpenAlgorithmProvider(&h.algorithm,BCRYPT_AES_ALGORITHM,nullptr,0)<0)return false;
 if(BCryptSetProperty(h.algorithm,BCRYPT_CHAINING_MODE,reinterpret_cast<PUCHAR>(const_cast<wchar_t*>(BCRYPT_CHAIN_MODE_GCM)),sizeof(BCRYPT_CHAIN_MODE_GCM),0)<0)return false;
 if(BCryptGenerateSymmetricKey(h.algorithm,&h.key,nullptr,0,const_cast<PUCHAR>(key.bytes.data()),ULONG(key.bytes.size()),0)<0)return false;
 BCRYPT_AUTHENTICATED_CIPHER_MODE_INFO auth;BCRYPT_INIT_AUTH_MODE_INFO(auth);
 auth.pbNonce=packet.data()+24;auth.cbNonce=12;auth.pbTag=packet.data()+36;auth.cbTag=16;
 auth.pbAuthData=packet.data();auth.cbAuthData=36;
 output.resize(input.size());ULONG written=0;unsigned char dummy{};
 auto source=input.empty()?&dummy:const_cast<PUCHAR>(input.data());auto dest=output.empty()?&dummy:output.data();
 auto status=encrypt?BCryptEncrypt(h.key,source,ULONG(input.size()),&auth,nullptr,0,dest,ULONG(output.size()),&written,0):
 BCryptDecrypt(h.key,source,ULONG(input.size()),&auth,nullptr,0,dest,ULONG(output.size()),&written,0);
 if(status<0){if(!output.empty())SecureZeroMemory(output.data(),output.size());output.clear();return false;}output.resize(written);return true;
}
std::wstring encode(const Bytes& packet){const wchar_t* alphabet=L"喵咪呜嗷";std::wstring out=L"MP1:";for(auto b:packet)for(int s=6;s>=0;s-=2)out+=alphabet[(b>>s)&3];return out;}
bool decode(const std::wstring& text,Bytes& packet){
 if(text.size()>70000||text.rfind(L"MP1:",0)!=0)return false;int count=0;unsigned byte=0;
 for(size_t i=4;i<text.size();++i){wchar_t c=text[i];if(c==L' '||c==L'\r'||c==L'\n'||c==L'·')continue;
 const auto p=std::wstring(L"喵咪呜嗷").find(c);if(p==std::wstring::npos)return false;byte=(byte<<2)|unsigned(p);if(++count==4){packet.push_back(static_cast<unsigned char>(byte));count=0;byte=0;}}
 return count==0&&packet.size()>=52&&packet.size()<=16436;
}
}
CipherResult privateEncrypt(const std::wstring& text,const std::wstring& password){
 auto data=utf8(text);if(Engine::codePointCount(text)>4096||data.size()>16384||(!text.empty()&&data.empty()))return {false,L"",L"正文超过限制或包含无效Unicode"};
 // Header: MPV1, Argon2id v19, 64MiB/3/1; salt16, nonce12, tag16.
 Bytes packet(52);packet[0]='M';packet[1]='P';packet[2]=1;packet[3]=19;packet[4]=16;packet[5]=3;packet[6]=1;packet[7]=0;
 if(BCryptGenRandom(nullptr,packet.data()+8,28,BCRYPT_USE_SYSTEM_PREFERRED_RNG)<0)return {false,L"",L"安全随机数生成失败"};
 KeyMaterial key;if(!derive(password,packet.data()+8,key))return {false,L"",L"密码需为8–64字符，UTF-8不超过256字节"};
 Bytes input(data.begin(),data.end()),encrypted;
 if(!crypt(true,key,packet,input,encrypted))return {false,L"",L"加密失败"};
 packet.insert(packet.end(),encrypted.begin(),encrypted.end());return {true,encode(packet),L""};
}
CipherResult privateDecrypt(const std::wstring& text,const std::wstring& password){
 Bytes packet;if(!decode(text,packet))return {false,L"",L"密文格式或长度无效"};
 const unsigned char header[]={ 'M','P',1,19,16,3,1,0 };
 if(!std::equal(std::begin(header),std::end(header),packet.begin()))return {false,L"",L"不支持的协议版本或算法参数"};
 KeyMaterial key;if(!derive(password,packet.data()+8,key))return {false,L"",L"密码格式不符合要求"};
 Bytes input(packet.begin()+52,packet.end()),plain;
 if(!crypt(false,key,packet,input,plain))return {false,L"",L"密码错误或密文已被修改"};
 std::wstring result;if(!wide(plain,result)||Engine::codePointCount(result)>4096)return {false,L"",L"解密内容编码无效"};
 if(!plain.empty())SecureZeroMemory(plain.data(),plain.size());return {true,result,L""};
}
}
