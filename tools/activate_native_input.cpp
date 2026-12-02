#include <Windows.h>
#include <msctf.h>
#include <wrl/client.h>
#include <iostream>
#include "app_state.hpp"
using Microsoft::WRL::ComPtr;
int main(int argc,char**){
 if(argc>1){meow::AppState state;state.load();state.inputMode=meow::InputMode::Hybrid;state.globalEnabled=true;state.integrationEnabled=true;state.paused=false;state.saveAll();}
 auto initialized=CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);if(FAILED(initialized))return 1;
 // 喵化协议统一构建的 Weasel TSF 组件（与小狼毫原有 CLSID 不同，互不覆盖）。
 const CLSID service={0x75e97f12,0x6b41,0x42d2,{0x9f,0x74,0x21,0xb2,0xf8,0xa9,0x11,0xd4}};
 const GUID profile={0xa2f8a5c4,0x099b,0x44bf,{0x84,0xe5,0x33,0xc8,0x5d,0x4a,0xf5,0x9e}};
 HRESULT hr;
 {ComPtr<ITfInputProcessorProfiles> profiles;
 hr=CoCreateInstance(CLSID_TF_InputProcessorProfiles,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&profiles));
 if(SUCCEEDED(hr))hr=profiles->EnableLanguageProfile(service,0x0804,profile,TRUE);
 ComPtr<ITfInputProcessorProfileMgr> manager;
 if(SUCCEEDED(hr))hr=CoCreateInstance(CLSID_TF_InputProcessorProfiles,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&manager));
 if(SUCCEEDED(hr))hr=manager->ActivateProfile(TF_PROFILETYPE_INPUTPROCESSOR,0x0804,service,profile,nullptr,TF_IPPMF_FORSESSION);
 std::cout<<"Activation HRESULT: "<<std::hex<<static_cast<unsigned long>(hr)<<"\n";
 }CoUninitialize();return SUCCEEDED(hr)?0:1;
}
