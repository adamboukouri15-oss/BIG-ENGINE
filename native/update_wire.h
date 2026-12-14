#pragma once
// Strict ASCII metadata. The download URL is derived, never supplied by the feed.
namespace novaUpdate {
constexpr unsigned maxPackage=20*1024*1024;
struct Version{unsigned part[3];};
inline bool version(const char* s,Version& v){
 for(unsigned i=0;i<3;i++){
  unsigned x=0,n=0;while(*s>='0'&&*s<='9'){if(++n>5)return false;x=x*10+unsigned(*s++-'0');}
  if(!n)return false;v.part[i]=x;if(i<2&&*s++!='.')return false;
 }return !*s;
}
inline int compare(Version a,Version b){for(unsigned i=0;i<3;i++)if(a.part[i]!=b.part[i])return a.part[i]>b.part[i]?1:-1;return 0;}
inline int hex(char c){return c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:-1;}
inline bool same(const char*a,const char*b){while(*a&&*a==*b){++a;++b;}return *a==*b;}
struct Package{char versionText[18],sha[41],digestText[65];unsigned bytes;unsigned char digest[32];Version ver;};
inline bool field(const char*& p,const char* end,char* out,unsigned cap){
 unsigned n=0;while(p<end&&*p!='\n'){if(n+1>=cap||*p<32||*p>126)return false;out[n++]=*p++;}
 if(p==end||!n)return false;++p;out[n]=0;return true;
}
inline bool parse(const char* data,unsigned len,Package& out){
 if(!data||!len||len>256)return false;
 Package p{};char magic[10],size[12];const char* cur=data,*end=data+len;
 if(!field(cur,end,magic,sizeof magic)||!same(magic,"NOVADEV1")||!field(cur,end,p.versionText,sizeof p.versionText)||!version(p.versionText,p.ver)||
    !field(cur,end,p.sha,sizeof p.sha)||!field(cur,end,size,sizeof size)||!field(cur,end,p.digestText,sizeof p.digestText)||cur!=end)return false;
 for(unsigned i=0;i<40;i++)if(hex(p.sha[i])<0)return false;
 if(p.sha[40])return false;
 for(unsigned i=0;size[i];i++){if(size[i]<'0'||size[i]>'9'||p.bytes>(maxPackage-unsigned(size[i]-'0'))/10)return false;p.bytes=p.bytes*10+unsigned(size[i]-'0');}
 if(!p.bytes||p.bytes>maxPackage)return false;
 for(unsigned i=0;i<32;i++){int a=hex(p.digestText[i*2]),b=hex(p.digestText[i*2+1]);if(a<0||b<0)return false;p.digest[i]=static_cast<unsigned char>(a*16+b);}
 if(p.digestText[64])return false;out=p;return true;
}
template<class C> inline bool append(C* out,unsigned cap,unsigned& n,const char* text){while(*text){if(n+1>=cap)return false;out[n++]=C(*text++);}out[n]=0;return true;}
inline bool downloadPath(const Package&p,wchar_t*out,unsigned cap){
 unsigned n=0;return append(out,cap,n,"/adamboukouri15-oss/NOVA-ENGINE/releases/download/dev-v")&&append(out,cap,n,p.versionText)&&append(out,cap,n,"-")&&append(out,cap,n,p.sha)&&append(out,cap,n,"/NOVA-ENGINE-V")&&append(out,cap,n,p.versionText)&&append(out,cap,n,"-DEV-")&&append(out,cap,n,p.sha)&&append(out,cap,n,".zip");
}
inline bool wideSame(const wchar_t*a,const wchar_t*b){while(*a&&*a==*b){++a;++b;}return *a==*b;}
inline bool splitRedirect(const wchar_t* url,wchar_t* host,unsigned hostCap,wchar_t* path,unsigned pathCap){
 const wchar_t* prefix=L"https://";while(*prefix)if(*url++!=*prefix++)return false;
 unsigned n=0;while(*url&&*url!='/'){if(n+1>=hostCap||!((*url>='a'&&*url<='z')||*url=='.'||*url=='-'))return false;host[n++]=*url++;}
 host[n]=0;if(!wideSame(host,L"github.com")&&!wideSame(host,L"release-assets.githubusercontent.com")&&!wideSame(host,L"objects.githubusercontent.com"))return false;
 if(*url!='/')return false;n=0;while(*url){if(n+1>=pathCap||*url<33||*url>126||*url=='#'||*url=='\\')return false;path[n++]=*url++;}path[n]=0;return n>1;
}
}
