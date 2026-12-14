#pragma once
#include "assets.h"
#include "gltf_json.h"
namespace novaGltf {
constexpr unsigned maxFile=2*1024*1024,maxBinary=1024*1024;
inline unsigned readLE(const unsigned char* p,unsigned n=4){unsigned v=0;for(unsigned i=0;i<n;i++)v|=unsigned(p[i])<<(8*i);return v;}
inline float readFloat(const unsigned char* p){unsigned bits=readLE(p);float f;__builtin_memcpy(&f,&bits,4);return f;}
inline int digit64(unsigned c){return c>='A'&&c<='Z'?int(c-'A'):c>='a'&&c<='z'?int(c-'a'+26):c>='0'&&c<='9'?int(c-'0'+52):c=='+'?62:c=='/'?63:-1;}
inline bool decode64(const Json& j,int token,unsigned char* out,unsigned expected){
 if(token<0||j.t[token].kind!='"')return false;
 unsigned p=j.t[token].begin+1,end=j.t[token].end-1;
 const char* prefixes[]={"data:application/octet-stream;base64,","data:application/gltf-buffer;base64,"};
 bool match=false;
 for(auto prefix:prefixes){unsigned k=p;while(*prefix&&k<end&&j.s[k]==*prefix){k++;prefix++;}if(!*prefix){p=k;match=true;break;}}
 if(!match||(end-p)%4)return false;
 unsigned n=0;
 while(p<end){
  int a=digit64(j.s[p]),b=digit64(j.s[p+1]),c=digit64(j.s[p+2]),d=digit64(j.s[p+3]);bool pad2=j.s[p+2]=='=',pad3=j.s[p+3]=='=';
  if(a<0||b<0||(!pad2&&c<0)||(!pad3&&d<0)||(pad2&&!pad3)||((pad2||pad3)&&p+4!=end))return false;
  if(n>=expected)return false;out[n++]=static_cast<unsigned char>((a<<2)|(b>>4));
  if(!pad2){if(n>=expected)return false;out[n++]=static_cast<unsigned char>((b<<4)|(c>>2));}
  if(!pad3){if(n>=expected)return false;out[n++]=static_cast<unsigned char>((c<<6)|d);}
  if((pad2&&(b&15))||(!pad2&&pad3&&(c&3)))return false;
  p+=4;
 }return n==expected;
}
struct Access {const unsigned char* p;unsigned count,stride,component;};
using LocalBuffer=bool(*)(const char*,unsigned char*,unsigned,void*);
// Only a single adjacent ASCII .bin filename; never a URL or a path.
inline bool localName(const Json& j,int token,char (&name)[128]){
 if(token<0||j.t[token].kind!='"')return false;
 unsigned a=j.t[token].begin+1,n=j.t[token].end-1-a;
 if(n<5||n>=128)return false;
 for(unsigned i=0;i<n;i++){
  char c=char(j.s[a+i]);
  if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'||c=='-'||c=='.'||c==' '))return false;
  if(c=='.'&&(i==0||j.s[a+i-1]=='.'))return false;
  name[i]=c;
 }
 name[n]=0;
 return name[n-4]=='.'&&(name[n-3]=='b'||name[n-3]=='B')&&(name[n-2]=='i'||name[n-2]=='I')&&(name[n-1]=='n'||name[n-1]=='N');
}
struct Importer {
 Json j;unsigned char decoded[maxBinary];Mesh scratch;const unsigned char* bin=nullptr;unsigned size=0;
 bool access(unsigned index,bool position,Access& result){
  int a=j.item(j.field(0,"accessors"),index);
  if(a<0||!j.absent(a,"sparse")||!j.absent(a,"extensions"))return false;
  int norm=j.field(a,"normalized");
  if(norm!=-1&&(norm<0||j.t[norm].kind!='f'))return false;
  unsigned view=0,offset=0,n=0,component=0;
  if(!j.uintField(a,"bufferView",view)||!j.uintField(a,"byteOffset",offset,0)||!j.uintField(a,"count",n)||!n||!j.uintField(a,"componentType",component))return false;
  unsigned element=0;
  if(position){if(component!=5126||!j.eq(j.field(a,"type"),"VEC3")||n>MaxVertices)return false;element=12;}
  else {if(!j.eq(j.field(a,"type"),"SCALAR")||n>MaxTriangles*3)return false;element=component==5121?1:component==5123?2:component==5125?4:0;if(!element)return false;}
  int v=j.item(j.field(0,"bufferViews"),view);
  unsigned buffer=0,base=0,length=0,stride=0;
  if(v<0||!j.absent(v,"extensions")||!j.uintField(v,"buffer",buffer)||buffer||!j.uintField(v,"byteOffset",base,0)||!j.uintField(v,"byteLength",length)||!j.uintField(v,"byteStride",stride,element))return false;
  unsigned align=position?4:element;
  if(base>size||length>size-base||offset>length||element>length-offset||stride<element||stride>252||stride%align||base%align||offset%align||(!position&&stride!=element))return false;
  if(n-1>(length-offset-element)/stride)return false;
  result={bin+base+offset,n,stride,component};return true;
 }
 bool prepare(const unsigned char* data,unsigned len,LocalBuffer local=nullptr,void* context=nullptr){
  if(!data||!len||len>maxFile)return false;
  const unsigned char* json=data;unsigned jsonLen=len,binLen=0;bin=nullptr;size=0;
  bool glb=len>=4&&readLE(data)==0x46546c67;
  if(glb){
   if(len<28||readLE(data+4)!=2||readLE(data+8)!=len)return false;
   unsigned n=readLE(data+12);if(n%4||n>len-20||readLE(data+16)!=0x4e4f534a)return false;
   json=data+20;jsonLen=n;unsigned pos=20+n;
   if(len-pos<8)return false;
   binLen=readLE(data+pos);if(binLen%4||readLE(data+pos+4)!=0x004e4942||binLen!=len-pos-8)return false;
   bin=data+pos+8;
  }
  if(!j.parse(json,jsonLen))return false;
  int asset=j.field(0,"asset"),buffers=j.field(0,"buffers"),buffer=j.item(buffers,0);
  if(!j.eq(j.field(asset,"version"),"2.0")||!j.absent(asset,"minVersion")&&!j.eq(j.field(asset,"minVersion"),"2.0")||
     !j.absent(0,"extensionsRequired")||buffer<0||j.item(buffers,1)>=0||
     !j.uintField(buffer,"byteLength",size)||!size||size>maxBinary)return false;
  if(glb){if(!j.absent(buffer,"uri")||binLen<size||binLen-size>3)return false;}
  else{int uri=j.field(buffer,"uri");if(!decode64(j,uri,decoded,size)){char name[128]={};if(!local||!localName(j,uri,name)||!local(name,decoded,size,context))return false;}bin=decoded;}
  return true;
 }
 bool parse(Mesh& out,const unsigned char* data,unsigned len,const wchar_t* filename,LocalBuffer local=nullptr,void* context=nullptr){
  if(!filename||!prepare(data,len,local,context))return false;
  int meshes=j.field(0,"meshes"),mesh=j.item(meshes,0);
  if(mesh<0||j.item(meshes,1)>=0)return false;
  int primitives=j.field(mesh,"primitives");
  scratch={};Vec lo{},hi{};
  unsigned count=0;
  for(unsigned pi=0;;pi++){
   int p=j.item(primitives,pi);if(p<0)break;
   if(pi>=32||!j.absent(p,"extensions")||!j.absent(p,"targets"))return false;
   unsigned mode=0,pos=0;
   if(!j.uintField(p,"mode",mode,4)||mode!=4||!j.uintField(j.field(p,"attributes"),"POSITION",pos))return false;
   Access points{},indices{};
   if(!access(pos,true,points)||points.count>MaxVertices-scratch.vertices)return false;
   unsigned base=scratch.vertices;
   for(unsigned i=0;i<points.count;i++){
    const auto* b=points.p+i*points.stride;Vec v={readFloat(b),readFloat(b+4),readFloat(b+8)};
    if(!finiteRange(v.x,1000000)||!finiteRange(v.y,1000000)||!finiteRange(v.z,1000000))return false;
    if(!scratch.vertices)lo=hi=v;
    auto bound=[](float x,float& l,float& h){if(x<l)l=x;if(x>h)h=x;};
    bound(v.x,lo.x,hi.x);bound(v.y,lo.y,hi.y);bound(v.z,lo.z,hi.z);
    scratch.points[scratch.vertices++]=v;
   }
   int idx=j.field(p,"indices");unsigned n=points.count;
   if(idx!=-1){unsigned id=0;if(!j.uintAt(idx,id)||!access(id,false,indices))return false;n=indices.count;}
   if(n%3||n/3>MaxTriangles-scratch.triangles)return false;
   for(unsigned i=0;i<n;i+=3){
    unsigned ids[3];for(unsigned k=0;k<3;k++){
     unsigned v=idx==-1?i+k:readLE(indices.p+(i+k)*indices.stride,indices.stride);
     if(v>=points.count)return false;ids[k]=base+v;
    }
    if(ids[0]==ids[1]||ids[0]==ids[2]||ids[1]==ids[2])return false;
    scratch.faces[scratch.triangles++]={{static_cast<unsigned short>(ids[0]),static_cast<unsigned short>(ids[1]),static_cast<unsigned short>(ids[2])}};
   }count++;
  }
  if(!count||!scratch.triangles)return false;
  float x=hi.x-lo.x,y=hi.y-lo.y,z=hi.z-lo.z,longest=x>y?x:y;if(z>longest)longest=z;if(longest<.00001f)return false;
  auto scale=[&](float v){float a=2*v/longest;return a<.1f?.1f:a;};
  scratch.extent={scale(x),scale(y),scale(z)};
  for(unsigned i=0;i<scratch.vertices;i++){auto& v=scratch.points[i];v={(v.x-lo.x-x*.5f)*2/longest/scratch.extent.x,(v.y-lo.y-y*.5f)*2/longest/scratch.extent.y,(v.z-lo.z-z*.5f)*2/longest/scratch.extent.z};}
  for(unsigned i=0;i<43&&filename[i];i++)scratch.name[i]=filename[i]>=32&&filename[i]<127?char(filename[i]):'_';
  if(!validMesh(scratch))return false;
  out=scratch;return true;
 }
};
}
