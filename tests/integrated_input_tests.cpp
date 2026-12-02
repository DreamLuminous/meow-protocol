#include "integrated_input.hpp"
#include <filesystem>
#include <iostream>
int wmain(int argc,wchar_t** argv){
 if(argc!=4){std::cerr<<"runtime shared-data isolated-user-directory required\n";return 2;}
 meow::IntegratedInput engine;
 if(!engine.open(argv[1],argv[2],argv[3])){std::cerr<<"engine initialization failed\n";return 1;}
 meow::Style style;std::wstring committed;
 {
  meow::IntegratedInput second;
  if(!second.open(argv[1],argv[2],argv[3])){std::cerr<<"shared engine session failed\n";return 1;}
  second.key('z',0,style,false);second.clear();
 }
 for(const char c:std::string("nihao ")){auto frame=engine.key(c,0,style,true);committed+=frame.commit;}
 auto ending=engine.key('.',0,style,true);committed+=ending.commit;
 bool ok=committed.find(L"你好")!=std::wstring::npos&&committed.find(L"喵")!=std::wstring::npos;
 std::cout<<(ok?"Native pinyin + Meow Core passed\n":"Unexpected commit; native pipeline failed\n");
 return ok?0:1;
}
