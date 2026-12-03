#pragma once
#include <windows.h>
#include <winhttp.h>
#include <memory>
#include <string>
#pragma comment(lib,"winhttp.lib")
inline std::string apiHttp(const std::wstring& url,const std::wstring& key,const std::string& body){
    URL_COMPONENTS u{sizeof(u)};
    u.dwHostNameLength=u.dwUrlPathLength=u.dwExtraInfoLength=u.dwUserNameLength=u.dwPasswordLength=DWORD(-1);
    if(!WinHttpCrackUrl(url.c_str(),0,0,&u))throw std::wstring(L"接口地址无效");
    std::wstring host(u.lpszHostName,u.dwHostNameLength),path(u.lpszUrlPath,u.dwUrlPathLength);
    bool secure=u.nScheme==INTERNET_SCHEME_HTTPS;
    if((!secure && (u.nScheme!=INTERNET_SCHEME_HTTP || (host!=L"127.0.0.1"&&host!=L"localhost"&&host!=L"[::1]"&&host!=L"::1")))||u.dwExtraInfoLength||u.dwUserNameLength||u.dwPasswordLength||key.find_first_of(L"\r\n")!=key.npos)
        throw std::wstring(L"接口地址或凭据格式无效");
    using Handle=std::unique_ptr<void,decltype(&WinHttpCloseHandle)>;
    auto check=[](bool ok){if(!ok)throw L"网络请求失败，Windows 错误码 "+std::to_wstring(GetLastError());};
    Handle session(WinHttpOpen(L"MeowProtocol",WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,nullptr,nullptr,0),WinHttpCloseHandle);check(bool(session));
    WinHttpSetTimeouts(session.get(),5000,8000,10000,15000);
    Handle conn(WinHttpConnect(session.get(),host.c_str(),u.nPort,0),WinHttpCloseHandle);check(bool(conn));
    Handle req(WinHttpOpenRequest(conn.get(),L"POST",path.c_str(),nullptr,nullptr,nullptr,secure?WINHTTP_FLAG_SECURE:0),WinHttpCloseHandle);check(bool(req));
    DWORD flags=WINHTTP_DISABLE_REDIRECTS|WINHTTP_DISABLE_COOKIES;
    check(WinHttpSetOption(req.get(),WINHTTP_OPTION_DISABLE_FEATURE,&flags,sizeof(flags)));
    std::wstring headers=L"Content-Type: application/json\r\n";
    if(!key.empty())headers+=L"Authorization: Bearer "+key+L"\r\n";
    check(WinHttpSendRequest(req.get(),headers.c_str(),DWORD(-1),const_cast<char*>(body.data()),DWORD(body.size()),DWORD(body.size()),0));
    check(WinHttpReceiveResponse(req.get(),nullptr));
    DWORD status=0,size=sizeof(status);
    check(WinHttpQueryHeaders(req.get(),WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,nullptr,&status,&size,nullptr));
    if(status<200||status>=300)throw L"HTTP "+std::to_wstring(status);
    std::string result;char buffer[8192];DWORD read=0;
    do{check(WinHttpReadData(req.get(),buffer,sizeof(buffer),&read));result.append(buffer,read);if(result.size()>1024*1024)throw std::wstring(L"回复过长");}while(read);
    return result;
}
