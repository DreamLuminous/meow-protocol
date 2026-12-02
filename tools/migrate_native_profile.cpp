#include <Windows.h>
#include <msctf.h>
#include <string_view>
#include <string>

int wmain(int argc, wchar_t** argv) {
    const bool enable = argc > 1 && std::wstring_view(argv[1]) == L"--restore";
    const bool uninstall = argc > 1 && std::wstring_view(argv[1]) == L"--uninstall";
    const bool uninstallCurrent = argc > 1 && std::wstring_view(argv[1]) == L"--uninstall-current";
    const CLSID service={0x1c62d90e,0x6a15,0x4d18,{0xa2,0x93,0x21,0x15,0x63,0xb9,0x15,0x2a}};
    const CLSID currentService={0x75e97f12,0x6b41,0x42d2,{0x9f,0x74,0x21,0xb2,0xf8,0xa9,0x11,0xd4}};
    const GUID profile={0x56f2b70a,0x34f6,0x4bb7,{0xaa,0x17,0x84,0x0c,0x4e,0x9b,0x71,0x01}};
    if (FAILED(CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED))) return 1;
    ITfInputProcessorProfiles* profiles=nullptr;
    const HRESULT hr=CoCreateInstance(CLSID_TF_InputProcessorProfiles,nullptr,CLSCTX_INPROC_SERVER,IID_ITfInputProcessorProfiles,reinterpret_cast<void**>(&profiles));
    if (SUCCEEDED(hr)) {
        if(uninstall) profiles->Unregister(service);
        else if(!uninstallCurrent) profiles->EnableLanguageProfile(service,0x0804,profile,enable?TRUE:FALSE);
        profiles->Release();
    }
    if(uninstall){
        ITfCategoryMgr* categories=nullptr;
        if(SUCCEEDED(CoCreateInstance(CLSID_TF_CategoryMgr,nullptr,CLSCTX_INPROC_SERVER,IID_ITfCategoryMgr,reinterpret_cast<void**>(&categories)))){
            categories->UnregisterCategory(service,GUID_TFCAT_TIP_KEYBOARD,service);
            categories->Release();
        }
        wchar_t id[40]{};StringFromGUID2(service,id,40);
        RegDeleteTreeW(HKEY_LOCAL_MACHINE,(std::wstring(L"Software\\Classes\\CLSID\\")+id).c_str());
    }
    if(uninstallCurrent){
        if(SUCCEEDED(hr)){
            ITfInputProcessorProfiles* currentProfiles=nullptr;
            if(SUCCEEDED(CoCreateInstance(CLSID_TF_InputProcessorProfiles,nullptr,CLSCTX_INPROC_SERVER,IID_ITfInputProcessorProfiles,reinterpret_cast<void**>(&currentProfiles)))){
                currentProfiles->Unregister(currentService);
                currentProfiles->Release();
            }
        }
        wchar_t id[40]{};StringFromGUID2(currentService,id,40);
        RegDeleteTreeW(HKEY_LOCAL_MACHINE,(std::wstring(L"Software\\Classes\\CLSID\\")+id).c_str());
        RegDeleteTreeW(HKEY_LOCAL_MACHINE,(std::wstring(L"Software\\Microsoft\\CTF\\TIP\\")+id).c_str());
    }
    CoUninitialize();
    return SUCCEEDED(hr)?0:1;
}
