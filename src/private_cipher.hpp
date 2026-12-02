#pragma once
#include <string>
namespace meow {
struct CipherResult { bool ok=false; std::wstring text,error; };
CipherResult privateEncrypt(const std::wstring& text,const std::wstring& password);
CipherResult privateDecrypt(const std::wstring& text,const std::wstring& password);
}
