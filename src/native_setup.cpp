#include <Windows.h>
#include <shlobj.h>
#include <filesystem>
#include <string>
namespace fs=std::filesystem;
int WINAPI wWinMain(HINSTANCE,HINSTANCE,PWSTR command,int){
 CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
 wchar_t self[32768]{};GetModuleFileNameW(nullptr,self,32768);auto source=fs::path(self).parent_path();
 PWSTR local=nullptr;if(FAILED(SHGetKnownFolderPath(FOLDERID_LocalAppData,0,nullptr,&local)))return 1;
 auto destination=fs::path(local)/L"DreamWalk"/L"MeowProtocol"/L"native-input"/L"0.1";CoTaskMemFree(local);
 const bool uninstall=wcsstr(command,L"--uninstall")!=nullptr;
 const bool quiet=wcsstr(command,L"--quiet")!=nullptr;
 if(!quiet&&MessageBoxW(nullptr,uninstall?L"从Windows输入法列表注销喵化协议输入法？用户配置和词库会保留。":L"安装喵化协议原生输入法？它直接集成Rime拼音引擎和喵化核心，不需要安装小狼毫。现有系统输入法不会被移除。",L"喵化协议输入法",MB_YESNO|MB_ICONQUESTION)!=IDYES){CoUninitialize();return 0;}
 try{
  if(!uninstall){
   if(!fs::exists(source/L"meow-input.dll")||!fs::exists(source/L"runtime"/L"rime.dll")||!fs::exists(source/L"runtime"/L"data"/L"luna_pinyin.schema.yaml")){
    MessageBoxW(nullptr,L"安装文件不完整。请完整解压原生输入法发行包，保留runtime文件夹。",L"无法安装",MB_OK|MB_ICONERROR);CoUninitialize();return 2;
   }
   fs::create_directories(destination);
   fs::copy_file(source/L"meow-input.dll",destination/L"meow-input.dll",fs::copy_options::overwrite_existing);
   fs::create_directories(destination/L"runtime");
   fs::copy(source/L"runtime",destination/L"runtime",fs::copy_options::recursive|fs::copy_options::overwrite_existing);
  }
  auto dll=destination/L"meow-input.dll";auto module=LoadLibraryExW(dll.c_str(),nullptr,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_SYSTEM32);
  if(!module)throw fs::filesystem_error("LoadLibrary",dll,std::error_code(GetLastError(),std::system_category()));
  auto operation=reinterpret_cast<HRESULT(WINAPI*)()>(GetProcAddress(module,uninstall?"DllUnregisterServer":"DllRegisterServer"));
  auto result=operation?operation():E_NOINTERFACE;FreeLibrary(module);
  if(FAILED(result)){auto text=L"输入法注册操作失败，错误码："+std::to_wstring(static_cast<unsigned long>(result));MessageBoxW(nullptr,text.c_str(),L"未完成",MB_OK|MB_ICONERROR);CoUninitialize();return 3;}
  if(!quiet)MessageBoxW(nullptr,uninstall?L"输入法已注销。现有应用中的组件会在关闭应用后释放，个人词库已保留。":L"已注册喵化协议输入法。请在Windows输入法列表中选择它；首次启用会准备拼音词库。",L"操作完成",MB_OK|MB_ICONINFORMATION);
 }catch(const std::exception&){MessageBoxW(nullptr,L"文件部署失败，可能有应用仍在使用旧版输入法。请关闭相关应用后重试。",L"未完成",MB_OK|MB_ICONERROR);CoUninitialize();return 4;}
 CoUninitialize();return 0;
}
