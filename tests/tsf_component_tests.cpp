#include <Windows.h>
#include <msctf.h>
#include <iostream>
int wmain(int argc,wchar_t** argv){
 if(argc!=2)return 2;HMODULE module=LoadLibraryExW(argv[1],nullptr,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_SYSTEM32);if(!module)return 1;
 auto get=reinterpret_cast<HRESULT(WINAPI*)(REFCLSID,REFIID,void**)>(GetProcAddress(module,"DllGetClassObject"));
 auto unload=reinterpret_cast<HRESULT(WINAPI*)()>(GetProcAddress(module,"DllCanUnloadNow"));
 if(!get||!unload)return 1;
 const CLSID clsid={0x1c62d90e,0x6a15,0x4d18,{0xa2,0x93,0x21,0x15,0x63,0xb9,0x15,0x2a}};
 IClassFactory* factory=nullptr;ITfTextInputProcessorEx* service=nullptr;
 bool ok=unload()==S_OK&&SUCCEEDED(get(clsid,IID_IClassFactory,reinterpret_cast<void**>(&factory)));
 if(ok)ok=unload()==S_FALSE&&SUCCEEDED(factory->CreateInstance(nullptr,IID_ITfTextInputProcessorEx,reinterpret_cast<void**>(&service)));
 if(service){ITfKeyEventSink* keys=nullptr;ok=ok&&SUCCEEDED(service->QueryInterface(IID_ITfKeyEventSink,reinterpret_cast<void**>(&keys)));if(keys)keys->Release();service->Release();}
 if(factory)factory->Release();ok=ok&&unload()==S_OK;FreeLibrary(module);
 std::cout<<(ok?"TSF component interfaces and lifetime passed\n":"TSF component check failed\n");return ok?0:1;
}
