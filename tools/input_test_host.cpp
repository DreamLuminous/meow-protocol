#include <Windows.h>
#include <msctf.h>
LRESULT CALLBACK proc(HWND window,UINT message,WPARAM w,LPARAM l){
 static HWND editor=nullptr;
 if(message==WM_CREATE){editor=CreateWindowExW(WS_EX_CLIENTEDGE,L"EDIT",L"",WS_CHILD|WS_VISIBLE|WS_VSCROLL|ES_MULTILINE|ES_AUTOVSCROLL,12,12,680,390,window,nullptr,GetModuleHandleW(nullptr),nullptr);SendMessageW(editor,WM_SETFONT,reinterpret_cast<WPARAM>(GetStockObject(DEFAULT_GUI_FONT)),TRUE);SetFocus(editor);return 0;}
 if(message==WM_SIZE){MoveWindow(editor,12,12,LOWORD(l)-24,HIWORD(l)-24,TRUE);return 0;}
 if(message==WM_SETFOCUS){SetFocus(editor);return 0;}
 if(message==WM_DESTROY){PostQuitMessage(0);return 0;}
 return DefWindowProcW(window,message,w,l);
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR,int show){
 CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);ITfThreadMgr* manager=nullptr;TfClientId client=TF_CLIENTID_NULL;
 if(SUCCEEDED(CoCreateInstance(CLSID_TF_ThreadMgr,nullptr,CLSCTX_INPROC_SERVER,IID_ITfThreadMgr,reinterpret_cast<void**>(&manager))))manager->Activate(&client);
 WNDCLASSW cls{};cls.lpfnWndProc=proc;cls.hInstance=instance;cls.lpszClassName=L"MeowInputCompatibilityTest";cls.hCursor=LoadCursorW(nullptr,IDC_IBEAM);RegisterClassW(&cls);
 auto window=CreateWindowW(cls.lpszClassName,L"喵化协议 · 隔离输入测试",WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,720,460,nullptr,nullptr,instance,nullptr);
 ShowWindow(window,show);MSG message{};while(GetMessageW(&message,nullptr,0,0)>0){TranslateMessage(&message);DispatchMessageW(&message);}if(manager){manager->Deactivate();manager->Release();}CoUninitialize();return 0;
}
