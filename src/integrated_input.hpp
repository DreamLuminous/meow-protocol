#pragma once
#include "meow_core.hpp"
#include <Windows.h>
#include <string>
#include <vector>
#include <rime_api.h>
namespace meow {
struct InputFrame {
 bool handled=false;
 std::wstring commit,originalCommit,preedit;
 std::vector<std::wstring> candidates;
 Result conversion;
};
// One engine per process. Windows host and desktop tests use this identical pipeline.
class IntegratedInput {
 HMODULE module_{};
 RimeApi* api_{};
 uintptr_t session_{};
 bool initialized_=false;
 Engine converter_;
 std::wstring sentence_;
public:
 IntegratedInput()=default;
 IntegratedInput(const IntegratedInput&)=delete;
 IntegratedInput& operator=(const IntegratedInput&)=delete;
 ~IntegratedInput();
 bool open(const std::wstring& runtime,const std::wstring& shared,const std::wstring& user);
 InputFrame key(int code,int modifiers,const Style& style,bool enhance);
 void clear();
};
}
