#pragma once
#include <Windows.h>
namespace meow {
class StateLock {
 HANDLE mutex_{};bool locked_=false;
public:
 StateLock(){mutex_=CreateMutexW(nullptr,FALSE,L"Local\\DreamWalk.MeowProtocol.State.v1");if(mutex_){auto status=WaitForSingleObject(mutex_,100);locked_=status==WAIT_OBJECT_0||status==WAIT_ABANDONED;}}
 ~StateLock(){if(locked_)ReleaseMutex(mutex_);if(mutex_)CloseHandle(mutex_);}
 explicit operator bool()const{return locked_;}
};
}
