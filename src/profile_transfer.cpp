#include "profile_transfer.hpp"
#include "private_cipher.hpp"
#include <Windows.h>
#include <filesystem>
#include <fstream>
#include <vector>
#include <array>
#include <algorithm>

namespace meow { namespace {
constexpr std::array<const wchar_t*, 7> files{L"settings.json", L"styles.json", L"profile.json",
    L"input-apps.json", L"achievements-turing.json", L"achievements-von.json", L"achievements-neutral.json"};
std::string utf8(const std::wstring& w) {
    if (w.empty()) return {};
    int n=WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,w.data(),int(w.size()),nullptr,0,nullptr,nullptr);
    if(n<=0)return {};
    std::string out(size_t(n),'\0');
    return WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,w.data(),int(w.size()),out.data(),n,nullptr,nullptr)==n?out:std::string{};
}
bool wide(const std::string& s,std::wstring& out) {
    if(s.empty()){out.clear();return true;}
    int n=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,s.data(),int(s.size()),nullptr,0);
    if(n<=0)return false;
    out.resize(size_t(n));return MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,s.data(),int(s.size()),out.data(),n)==n;
}
bool read(const std::filesystem::path& path,std::string& out) {
    std::ifstream f(path,std::ios::binary);if(!f)return false;
    out.assign(std::istreambuf_iterator<char>(f),{});return f.good()||f.eof();
}
bool write(const std::filesystem::path& path,const std::string& data) {
    std::ofstream f(path,std::ios::binary|std::ios::trunc);if(!f)return false;
    f.write(data.data(),std::streamsize(data.size()));f.flush();return bool(f);
}
std::vector<std::string> split(const std::string& line,char separator) {
    std::vector<std::string> parts;size_t start=0;
    while(true){auto end=line.find(separator,start);parts.push_back(line.substr(start,end-start));if(end==std::string::npos)break;start=end+1;}
    return parts;
}
bool safeNick(const std::wstring& nick) {
    if(nick.empty()||nick.size()>32)return false;
    for(auto c:nick)if(c<32||c==L'\t'||c==L'\n'||c==L'\r')return false;
    return true;
}
}
TransferResult exportProfile(const std::wstring& directory,const std::wstring& nickname,
                             const std::wstring& password,const std::wstring& destination) {
    if(!safeNick(nickname)||password.size()<8||password.size()>64)return {false,L"请输入昵称及 8–64 字符的导出密码"};
    std::string archive="MEOWPROFILE1\n"+utf8(nickname)+"\n";
    for(size_t index=0;index<files.size();++index){
        std::string data;if(!read(std::filesystem::path(directory)/files[index],data))return {false,L"档案文件不完整，请重试"};
        if(data.size()>512*1024)return {false,L"档案文件超过安全限制"};
        std::wstring content;if(!wide(data,content))return {false,L"档案中存在无效文字编码"};
        size_t offset=0;unsigned chunk=0;
        do {
            size_t length=std::min<size_t>(2048,content.size()-offset);
            if(length&&offset+length<content.size()&&content[offset+length-1]>=0xD800&&content[offset+length-1]<=0xDBFF)--length;
            std::wstring part=content.substr(offset,length);
            auto cipher=privateEncrypt(nickname+L"\n"+part,password);
            if(!cipher.ok)return {false,cipher.error};
            archive+=std::to_string(index)+"\t"+std::to_string(chunk++)+"\t"+utf8(cipher.text)+"\n";
            offset+=length;
        }while(offset<content.size());
    }
    archive+="END\n";
    auto temp=std::filesystem::path(destination+L".tmp");
    if(!write(temp,archive))return {false,L"无法写入导出文件"};
    if(!MoveFileExW(temp.c_str(),destination.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))return {false,L"无法完成导出文件保存"};
    return {true,L"已生成加密档案，请妥善保管密码"};
}
TransferResult importProfile(const std::wstring& directory,const std::wstring& nickname,
                             const std::wstring& password,const std::wstring& source) {
    if(!safeNick(nickname)||password.size()<8||password.size()>64)return {false,L"请输入档案昵称及导出密码"};
    std::string archive;if(!read(source,archive)||archive.size()>4*1024*1024)return {false,L"档案无法读取或超过 4 MiB"};
    size_t pos=0;auto line=[&](){auto end=archive.find('\n',pos);if(end==std::string::npos)return std::string{};auto out=archive.substr(pos,end-pos);pos=end+1;return out;};
    if(line()!="MEOWPROFILE1"||line()!=utf8(nickname))return {false,L"档案昵称不一致，请填写创建档案时的昵称"};
    std::array<std::wstring,files.size()> decoded;
    std::array<unsigned,files.size()> sequence{};
    bool ended=false;
    while(pos<archive.size()){
        auto item=line();if(item=="END"){ended=pos==archive.size();break;}
        auto parts=split(item,'\t');if(parts.size()!=3)return {false,L"档案结构不完整"};
        size_t index=0;unsigned chunk=0;
        try{index=std::stoul(parts[0]);chunk=std::stoul(parts[1]);}catch(...){return {false,L"档案序号无效"};}
        if(index>=files.size()||chunk!=sequence[index]++||parts[2].size()>70000)return {false,L"档案顺序或密文长度无效"};
        std::wstring cipher;if(!wide(parts[2],cipher))return {false,L"档案密文编码无效"};
        auto result=privateDecrypt(cipher,password);
        if(!result.ok)return {false,L"密码错误或档案已损坏"};
        const auto prefix=nickname+L"\n";
        if(result.text.rfind(prefix,0)!=0)return {false,L"档案昵称验证失败"};
        decoded[index]+=result.text.substr(prefix.size());
        if(decoded[index].size()>512*1024)return {false,L"档案内容超过安全限制"};
    }
    if(!ended||std::any_of(sequence.begin(),sequence.end(),[](unsigned count){return count==0;}))return {false,L"档案缺少必要数据"};
    for(const auto& data:decoded)if(data.empty()||data.front()!=L'{'||data.back()!=L'}')return {false,L"档案内容格式无效"};
    const auto root=std::filesystem::path(directory);std::error_code ec;std::filesystem::create_directories(root,ec);
    if(ec)return {false,L"无法创建档案目录"};
    // Stage and validate every file before changing the live profile.
    for(size_t i=0;i<files.size();++i){
        const auto target=root/files[i];
        const auto temp=target.wstring()+L".import-tmp";
        if(!write(temp,utf8(decoded[i])))return {false,L"无法暂存恢复档案"};
    }
    for(size_t i=0;i<files.size();++i){
        const auto target=root/files[i];const auto backup=target.wstring()+L".before-import";
        ec.clear();if(std::filesystem::exists(target))std::filesystem::copy_file(target,backup,std::filesystem::copy_options::overwrite_existing,ec);
        if(ec)return {false,L"无法备份当前档案，未开始恢复"};
    }
    for(size_t i=0;i<files.size();++i){
        const auto target=root/files[i];const auto temp=target.wstring()+L".import-tmp";
        if(MoveFileExW(temp.c_str(),target.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))continue;
        for(size_t j=0;j<i;++j){
            const auto previous=root/files[j];const auto backup=previous.wstring()+L".before-import";
            if(std::filesystem::exists(backup))CopyFileW(backup.c_str(),previous.c_str(),FALSE);
        }
        return {false,L"恢复档案失败，原始文件已从备份回滚"};
    }
    return {true,L"档案已恢复；原数据备份为 .before-import"};
}
}
