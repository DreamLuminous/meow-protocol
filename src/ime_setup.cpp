#include <Windows.h>
#include <shellapi.h>
#include <shlobj.h>
#include <filesystem>
#include <fstream>
#include <string>

namespace {
bool extract(HINSTANCE instance,int id,const std::filesystem::path& destination){
 auto resource=FindResourceW(instance,MAKEINTRESOURCEW(id),RT_RCDATA);if(!resource)return false;
 auto data=LoadResource(instance,resource);auto size=SizeofResource(instance,resource);if(!data||!size)return false;
 std::ofstream stream(destination,std::ios::binary|std::ios::trunc);stream.write(static_cast<const char*>(LockResource(data)),size);return bool(stream);
}
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR commandLine,int){
 const bool configureOnly=wcsstr(commandLine,L"--configure-only")!=nullptr;
 if(configureOnly){
  PWSTR roaming=nullptr;if(FAILED(SHGetKnownFolderPath(FOLDERID_RoamingAppData,0,nullptr,&roaming)))return 1;
  auto directory=std::filesystem::path(roaming)/L"Rime";CoTaskMemFree(roaming);
  std::filesystem::create_directories(directory/L"lua");
  if(!extract(instance,202,directory/L"lua"/L"meow_processor.lua")||!extract(instance,203,directory/L"meow_pinyin.schema.yaml"))return 2;
  auto config=directory/L"default.custom.yaml";
  if(std::filesystem::exists(config)&&std::filesystem::file_size(config)>0)return 3;
  std::ofstream stream(config,std::ios::binary);stream<<"patch:\n  schema_list:\n    - schema: meow_pinyin\n    - schema: luna_pinyin\n";return stream?0:4;
 }
 if(MessageBoxW(nullptr,L"安装喵化拼音方案及官方小狼毫0.17.4。已有小狼毫用户可在下一步取消运行时安装，继续部署方案。\n\n本预览方案支持提交前喵化；原生TSF撤回与统计桥接尚未提供。是否继续？",L"喵化协议输入法配置",MB_YESNO|MB_ICONINFORMATION)!=IDYES)return 0;
 PWSTR roaming=nullptr;if(FAILED(SHGetKnownFolderPath(FOLDERID_RoamingAppData,0,nullptr,&roaming)))return 1;
 std::filesystem::path user=std::filesystem::path(roaming)/L"Rime";CoTaskMemFree(roaming);
 wchar_t configured[32768]{};DWORD bytes=sizeof(configured);
 if(RegGetValueW(HKEY_CURRENT_USER,L"Software\\Rime\\Weasel",L"RimeUserDir",RRF_RT_REG_SZ,nullptr,configured,&bytes)==ERROR_SUCCESS&&configured[0])user=configured;
 if(MessageBoxW(nullptr,L"是否运行官方小狼毫安装程序？如已安装请选择“否”。",L"运行组件",MB_YESNO|MB_ICONQUESTION)==IDYES){
  wchar_t temp[MAX_PATH]{};GetTempPathW(MAX_PATH,temp);auto runtime=std::filesystem::path(temp)/(L"meow-weasel-"+std::to_wstring(GetCurrentProcessId())+L".exe");
  if(!extract(instance,201,runtime))return 1;
  SHELLEXECUTEINFOW info{sizeof(info)};info.fMask=SEE_MASK_NOCLOSEPROCESS;info.lpVerb=L"open";info.lpFile=runtime.c_str();info.nShow=SW_SHOWNORMAL;
  if(!ShellExecuteExW(&info))return 1;
  if(info.hProcess){WaitForSingleObject(info.hProcess,INFINITE);CloseHandle(info.hProcess);}
  std::error_code error;std::filesystem::remove(runtime,error);
 }
 bytes=sizeof(configured);if(RegGetValueW(HKEY_CURRENT_USER,L"Software\\Rime\\Weasel",L"RimeUserDir",RRF_RT_REG_SZ,nullptr,configured,&bytes)==ERROR_SUCCESS&&configured[0])user=configured;
 std::filesystem::create_directories(user/L"lua");
 if(std::filesystem::exists(user/L"meow_pinyin.schema.yaml")||std::filesystem::exists(user/L"lua"/L"meow_processor.lua")){
  if(MessageBoxW(nullptr,L"已存在喵化方案。是否覆盖这两个喵化文件？现有其他方案不会修改。",L"更新喵化方案",MB_YESNO)!=IDYES)return 0;
 }
 if(!extract(instance,202,user/L"lua"/L"meow_processor.lua")||!extract(instance,203,user/L"meow_pinyin.schema.yaml"))return 1;
 auto patch=user/L"default.custom.yaml";
 if(!std::filesystem::exists(patch)||std::filesystem::file_size(patch)==0){
  std::ofstream stream(patch,std::ios::binary);stream<<"patch:\n  schema_list:\n    - schema: meow_pinyin\n    - schema: luna_pinyin\n";
 }else{
  MessageBoxW(nullptr,L"检测到已有自定义配置，已保留。请在default.custom.yaml的schema_list中添加schema: meow_pinyin。",L"保留已有配置",MB_OK);
 }
 MessageBoxW(nullptr,L"喵化方案文件已部署。请在小狼毫托盘菜单选择“重新部署”，然后在输入方案菜单选择“喵化拼音”。\n\n桌面端需开启全局喵化，并选择输入法或混合模式。",L"方案已部署",MB_OK|MB_ICONINFORMATION);return 0;
}
