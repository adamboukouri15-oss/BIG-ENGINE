// Real Windows transport test, executed only on a disposable CI runner.
#include <cstdio>
#include <cassert>
using U=unsigned;using D=unsigned long;using I=long;using W=unsigned long long;using L=long long;using H=void*;using B=int;using P=const wchar_t*;
#define DLL extern "C" __declspec(dllimport)
DLL H LoadLibraryExW(P,H,D);DLL H GetProcAddress(H,const char*);DLL B FreeLibrary(H);
DLL H CreateFileW(P,D,D,H,D,D,H);DLL B WriteFile(H,const void*,D,D*,H);DLL B ReadFile(H,void*,D,D*,H);
DLL B CloseHandle(H);DLL B FlushFileBuffers(H);DLL B MoveFileExW(P,P,D);DLL B DeleteFileW(P);
DLL W GetTickCount64();DLL D GetCurrentProcessId();DLL D GetTempPathW(D,wchar_t*);DLL D GetFileSize(H,D*);
#include "win_update_transport.h"
int main(){
 using namespace novaUpdate;
 Hash h;unsigned char abc[]={'a','b','c'};const char* digest="ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad";
 unsigned char expected[32];for(unsigned i=0;i<32;i++)expected[i]=static_cast<unsigned char>(hex(digest[i*2])*16+hex(digest[i*2+1]));
 assert(h.init()&&h.add(abc,3)&&h.match(expected));
 Package p{};assert(fetch(p));printf("Fetched DEV %s: %u bytes\n",p.versionText,p.bytes);
 wchar_t path[1024]={};D n=GetTempPathW(900,path);assert(n&&n<900);
 unsigned pos=n;assert(append(path,1024,pos,"nova-transport-"));char num[16];sprintf(num,"%lu",GetCurrentProcessId());assert(append(path,1024,pos,num)&&append(path,1024,pos,".zip"));
 assert(download(p,path)&&internetZone(path,false));
 H f=CreateFileW(path,0x80000000,1,nullptr,3,0x80,nullptr);assert(f!=(H)(L)-1);D high=0;assert(GetFileSize(f,&high)==p.bytes&&!high&&CloseHandle(f));
 assert(DeleteFileW(path));puts("Native WinHTTP download, CNG SHA-256, size and Internet zone verified");
}
