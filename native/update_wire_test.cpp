#include "update_wire.h"
#include <cassert>
#include <cstring>
#include <cstdio>
using namespace novaUpdate;
int main(){
 const char* good="NOVADEV1\n9.3.2\n0d54892f3e09ea011b78c1d9333b870b444e65a2\n951671\n254b916712baf8761db40b829a6f81e6566357bdb8af7a1c9db46a6be01abac7\n";
 Package p{};assert(parse(good,strlen(good),p)&&p.bytes==951671&&p.digest[0]==0x25);
 Version v{};assert(version("9.2.5",v)&&compare(p.ver,v)>0);assert(!version("9.2",v)&&!version("9.2.123456",v));
 assert(!parse(good,strlen(good)-1,p));char bad[256];strcpy(bad,good);bad[10]='x';assert(!parse(bad,strlen(bad),p));
 wchar_t h[80],path[512];assert(downloadPath(p,path,512));assert(splitRedirect(L"https://release-assets.githubusercontent.com/a?x=1",h,80,path,512));
 assert(!splitRedirect(L"http://github.com/a",h,80,path,512));assert(!splitRedirect(L"https://github.com.evil.test/a",h,80,path,512));assert(!splitRedirect(L"https://github.com:443/a",h,80,path,512));assert(!splitRedirect(L"https://github.com@evil.test/a",h,80,path,512));
 puts("Native updater: strict manifest, version, derived path, redirect allowlist passed");
}
