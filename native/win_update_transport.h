#pragma once
#include "update_wire.h"
// Win32 ABI types and file functions are provided by the caller.
// System DLLs loaded with LOAD_LIBRARY_SEARCH_SYSTEM32; no child process.
namespace novaUpdate {
struct Http {
 H dll=nullptr,session=nullptr,connection=nullptr,request=nullptr;
 using Open=H(*)(P,D,P,P,D); using Connect=H(*)(H,P,unsigned short,D);
 using Request=H(*)(H,P,P,P,P,P*,D);
 using Timeout=B(*)(H,int,int,int,int);using Option=B(*)(H,D,void*,D);
 using Send=B(*)(H,P,D,void*,D,D,W);using Receive=B(*)(H,void*);
 using Query=B(*)(H,D,P,void*,D*,D*);using Read=B(*)(H,void*,D,D*);
 using Close=B(*)(H);
 Open open=nullptr;Connect connect=nullptr;Request make=nullptr;Timeout timeouts=nullptr;Option option=nullptr;
 Send send=nullptr;Receive receive=nullptr;Query query=nullptr;Read readData=nullptr;Close close=nullptr;
 D status=0;
 void endRequest(){if(request){close(request);request=nullptr;}if(connection){close(connection);connection=nullptr;}}
 ~Http(){endRequest();if(session)close(session);if(dll)FreeLibrary(dll);}
 bool init(){
  dll=LoadLibraryExW(L"winhttp.dll",nullptr,0x800);if(!dll)return false;
  open=(Open)GetProcAddress(dll,"WinHttpOpen");connect=(Connect)GetProcAddress(dll,"WinHttpConnect");make=(Request)GetProcAddress(dll,"WinHttpOpenRequest");
  timeouts=(Timeout)GetProcAddress(dll,"WinHttpSetTimeouts");option=(Option)GetProcAddress(dll,"WinHttpSetOption");
  send=(Send)GetProcAddress(dll,"WinHttpSendRequest");receive=(Receive)GetProcAddress(dll,"WinHttpReceiveResponse");query=(Query)GetProcAddress(dll,"WinHttpQueryHeaders");
  readData=(Read)GetProcAddress(dll,"WinHttpReadData");close=(Close)GetProcAddress(dll,"WinHttpCloseHandle");
  if(!open||!connect||!make||!timeouts||!option||!send||!receive||!query||!readData||!close)return false;
  session=open(L"NOVA ENGINE native updater",4,nullptr,nullptr,0);
  if(!session)return false;
  D tls=0x800; // TLS 1.2, certificate checks remain enabled.
  return option(session,84,&tls,sizeof tls)&&timeouts(session,4000,6000,6000,6000);
 }
 bool get(P host,P path,bool redirects){
  if(!init())return false;
  static wchar_t nextHost[80],nextPath[4096],location[4096];
  for(unsigned hop=0;hop<5;hop++){
   endRequest();connection=connect(session,host,443,0);if(!connection)return false;
   request=make(connection,L"GET",path,nullptr,nullptr,nullptr,0x00800000);if(!request)return false;
   D disable=3; // WINHTTP_DISABLE_COOKIES | WINHTTP_DISABLE_REDIRECTS
   if(!option(request,63,&disable,sizeof disable)||!send(request,L"Cache-Control: no-cache\r\n",D(-1),nullptr,0,0,0)||!receive(request,nullptr))return false;
   D size=sizeof status;status=0;if(!query(request,19|0x20000000,nullptr,&status,&size,nullptr))return false;
   if(status==200)return true;
   if(!redirects||(status!=301&&status!=302&&status!=303&&status!=307&&status!=308))return false;
   size=sizeof location;location[0]=0;location[4095]=0;
   if(!query(request,33,nullptr,location,&size,nullptr)||size>=sizeof location||!splitRedirect(location,nextHost,80,nextPath,4096))return false;
   host=nextHost;path=nextPath;
  }return false;
 }
 bool read(void* data,D cap,D& count){count=0;return request&&readData(request,data,cap,&count)&&count<=cap;}
};
struct Hash{
 H dll=nullptr,alg=nullptr,hash=nullptr;
 using Open=I(*)(H*,P,P,D);using Create=I(*)(H,H*,unsigned char*,D,unsigned char*,D,D);
 using Data=I(*)(H,unsigned char*,D,D);using Finish=I(*)(H,unsigned char*,D,D);using Destroy=I(*)(H);using Close=I(*)(H,D);
 Data addData=nullptr;Finish finish=nullptr;Destroy destroy=nullptr;Close close=nullptr;
 ~Hash(){if(hash)destroy(hash);if(alg)close(alg,0);if(dll)FreeLibrary(dll);}
 bool init(){
  dll=LoadLibraryExW(L"bcrypt.dll",nullptr,0x800);if(!dll)return false;
  auto open=(Open)GetProcAddress(dll,"BCryptOpenAlgorithmProvider");auto create=(Create)GetProcAddress(dll,"BCryptCreateHash");
  addData=(Data)GetProcAddress(dll,"BCryptHashData");finish=(Finish)GetProcAddress(dll,"BCryptFinishHash");
  destroy=(Destroy)GetProcAddress(dll,"BCryptDestroyHash");close=(Close)GetProcAddress(dll,"BCryptCloseAlgorithmProvider");
  return open&&create&&addData&&finish&&destroy&&close&&open(&alg,L"SHA256",nullptr,0)>=0&&create(alg,&hash,nullptr,0,nullptr,0,0)>=0;
 }
 bool add(unsigned char* p,D n){return hash&&addData(hash,p,n,0)>=0;}
 bool match(const unsigned char* expected){
  unsigned char result[32];if(!hash||finish(hash,result,32,0)<0)return false;unsigned diff=0;
  for(unsigned i=0;i<32;i++)diff|=result[i]^expected[i];return !diff;
 }
};
inline bool fetch(Package& p){
 Http http;
 if(!http.get(L"raw.githubusercontent.com",L"/adamboukouri15-oss/NOVA-ENGINE/update-feed/dev-latest.txt",false))return false;
 char bytes[257];unsigned total=0;W start=GetTickCount64();
 for(;;){D n=0;if(total==sizeof bytes||GetTickCount64()-start>15000||!http.read(bytes+total,sizeof bytes-total,n))return false;if(!n)break;total+=n;}
 return parse(bytes,total,p);
}
inline bool pathSuffix(P path,wchar_t* out,unsigned cap,const char* suffix){
 unsigned n=0;while(*path){if(n+1>=cap)return false;out[n++]=*path++;}out[n]=0;return append(out,cap,n,suffix);
}
inline bool zipPath(P p){
 unsigned n=0;while(p[n]){if(n>=1023||(p[n]==':'&&n!=1))return false;n++;}
 if(n<7||p[1]!=':'||p[2]!='\\')return false;
 wchar_t a=p[n-3],b=p[n-2],c=p[n-1];
 return p[n-4]=='.'&&(a=='z'||a=='Z')&&(b=='i'||b=='I')&&(c=='p'||c=='P');
}
inline bool internetZone(P path,bool write){
 static wchar_t ads[1100];
 // Keep the exact UTF-16 ADS suffix inspectable in both optimized PE builds.
 static const wchar_t zoneSuffix[]=L":Zone.Identifier";
 const volatile wchar_t* suffix=zoneSuffix;
 unsigned pos=0;while(*path){if(pos+1>=1100)return false;ads[pos++]=*path++;}
 for(unsigned i=0;;i++){if(pos>=1100)return false;wchar_t c=suffix[i];ads[pos++]=c;if(!c)break;}
 const char marker[]="[ZoneTransfer]\r\nZoneId=3\r\n";
 if(write){
  H f=CreateFileW(ads,0x40000000,0,nullptr,2,0x80,nullptr);if(f==(H)(L)-1)return false;
  D n=0;bool ok=WriteFile(f,marker,sizeof marker-1,&n,nullptr)&&n==sizeof marker-1&&FlushFileBuffers(f);bool closed=CloseHandle(f);if(!ok||!closed)return false;
 }
 H f=CreateFileW(ads,0x80000000,1,nullptr,3,0x80,nullptr);if(f==(H)(L)-1)return false;
 char data[sizeof marker];D n=0;bool ok=ReadFile(f,data,sizeof data,&n,nullptr)&&n==sizeof marker-1;bool closed=CloseHandle(f);
 if(!ok||!closed)return false;for(unsigned i=0;i<n;i++)if(data[i]!=marker[i])return false;return true;
}
inline bool download(const Package&p,P dest){
 if(!zipPath(dest)||!p.bytes||p.bytes>maxPackage)return false;
 static wchar_t path[256],temp[1100];if(!downloadPath(p,path,256)||!pathSuffix(dest,temp,1100,".nova-"))return false;
 unsigned n=0;while(temp[n])n++;char digits[16];unsigned k=0;D pid=GetCurrentProcessId();
 do{digits[k++]=char('0'+pid%10);pid/=10;}while(pid);
 while(k)temp[n++]=digits[--k];temp[n]=0;if(!append(temp,1100,n,".partial"))return false;
 H f=CreateFileW(temp,0x40000000,0,nullptr,1,0x80,nullptr);if(f==(H)(L)-1)return false;
 bool ok=false;
 {
  Http http;Hash hash;static unsigned char data[32768];unsigned total=0;W start=GetTickCount64();
  if(hash.init()&&http.get(L"github.com",path,true)){
   for(;;){
    D got=0,written=0;
    if(GetTickCount64()-start>60000||!http.read(data,sizeof data,got)||got>p.bytes-total)break;
    if(!got){ok=total==p.bytes&&hash.match(p.digest)&&FlushFileBuffers(f);break;}
    if(!hash.add(data,got)||!WriteFile(f,data,got,&written,nullptr)||written!=got)break;total+=got;
   }
  }
 }
 bool closed=CloseHandle(f);ok=ok&&closed&&internetZone(temp,true);
 if(ok){ok=MoveFileExW(temp,dest,8);if(ok&&!internetZone(dest,false)){DeleteFileW(dest);ok=false;}}
 if(!ok)DeleteFileW(temp);return ok;
}
}
