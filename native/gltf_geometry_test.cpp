#include "import_gltf_geometry.h"
#include "static_preview.h"
#include "mesh_project.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
static novaGltf::Importer importer;
static novaGltf::StaticPreview detailed;
static Mesh m;
static Library library,restored;
static MeshProject bundle;
using Bytes=std::vector<unsigned char>;
static void put(Bytes& b,unsigned v){for(unsigned i=0;i<4;i++)b.push_back((v>>(8*i))&255);}
static void f32(Bytes& b,float f){unsigned v;std::memcpy(&v,&f,4);put(b,v);}
static Bytes geometry(){Bytes b;for(float f:{0.f,0.f,0.f,1.f,0.f,0.f,0.f,1.f,0.f})f32(b,f);b.insert(b.end(),{0,0,1,0,2,0});return b;}
static std::string encode(const Bytes& b){
 const char* a="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";std::string s;
 for(size_t i=0;i<b.size();i+=3){unsigned v=unsigned(b[i])<<16;if(i+1<b.size())v|=unsigned(b[i+1])<<8;if(i+2<b.size())v|=b[i+2];
 s+=a[(v>>18)&63];s+=a[(v>>12)&63];s+=i+1<b.size()?a[(v>>6)&63]:'=';s+=i+2<b.size()?a[v&63]:'=';}return s;
}
static std::string json(const std::string& uri=""){
 return R"({"asset":{"version":"2.0"},"buffers":[{"byteLength":42)"+uri+
 R"(}],"bufferViews":[{"buffer":0,"byteLength":36},{"buffer":0,"byteOffset":36,"byteLength":6}],"accessors":[{"bufferView":0,"componentType":5126,"count":3,"type":"VEC3"},{"bufferView":1,"componentType":5123,"count":3,"type":"SCALAR"}],"meshes":[{"primitives":[{"attributes":{"POSITION":0},"indices":1}]}]})";
}
static Bytes glb(std::string j,Bytes bin){
 while(j.size()%4)j+=' ';while(bin.size()%4)bin.push_back(0);
 Bytes b;put(b,0x46546c67);put(b,2);put(b,unsigned(28+j.size()+bin.size()));put(b,unsigned(j.size()));put(b,0x4e4f534a);
 b.insert(b.end(),j.begin(),j.end());put(b,unsigned(bin.size()));put(b,0x004e4942);b.insert(b.end(),bin.begin(),bin.end());return b;
}
static bool parse(const Bytes& b){return importer.parse(m,b.data(),unsigned(b.size()),L"triangle.glb");}
static bool parse(const std::string& j){return importer.parse(m,reinterpret_cast<const unsigned char*>(j.data()),unsigned(j.size()),L"triangle.gltf");}
static unsigned localCalls=0;
static bool localRead(const char* name,unsigned char* out,unsigned n,void* context){
 ++localCalls;auto& b=*static_cast<Bytes*>(context);
 if(std::strcmp(name,"triangle.bin")||n!=b.size())return false;
 std::memcpy(out,b.data(),n);return true;
}
int main(){
 auto bin=geometry();auto j=json();auto b=glb(j,bin);
 auto local=[&](const std::string& uri){auto doc=json(",\"uri\":\""+uri+"\"");return importer.parse(m,reinterpret_cast<const unsigned char*>(doc.data()),unsigned(doc.size()),L"local.gltf",localRead,&bin);};
 assert(local("triangle.bin")&&localCalls==1);
 for(auto bad:{"../triangle.bin","sub/triangle.bin","C:triangle.bin","https://example.invalid/triangle.bin","%2e%2e.bin",".hidden.bin","a..bin","triangle.exe"})assert(!local(bad));
 assert(localCalls==1);
 assert(!local("missing.bin")&&localCalls==2);
 assert(parse(b)&&m.vertices==3&&m.triangles==1&&validMesh(m));assert(m.faces[0].index[2]==2);
 assert(parse(json(",\"uri\":\"data:application/octet-stream;base64,"+encode(bin)+"\"")));
 assert(parse(json(",\"uri\":\"data:application/gltf-buffer;base64,"+encode(bin)+"\"")));
 assert(!parse(json(",\"uri\":\"triangle.bin\"")));
 assert(!parse(json(",\"uri\":\"https://example.invalid/file.bin\"")));
 assert(!parse(json(",\"uri\":\"data:application/octet-stream;base64,====\"")));
 for(unsigned n=0;n<b.size();n++)assert(!importer.parse(m,b.data(),n,L"truncated"));
 auto bad=b;bad[4]=1;assert(!parse(bad));
 bad=b;bad[16]=0;assert(!parse(bad));
 auto invalid=bin;invalid[40]=3;assert(!parse(glb(j,invalid)));
 invalid=bin;invalid[40]=0;assert(!parse(glb(j,invalid)));
 invalid=bin;invalid[3]=0x7f;invalid[2]=0xc0;assert(!parse(glb(j,invalid)));
 auto edit=[&](const char* old,const char* replacement){auto q=j;auto p=q.find(old);assert(p!=std::string::npos);q.replace(p,std::strlen(old),replacement);return q;};
 assert(!parse(glb(edit("\"byteOffset\":36","\"byteOffset\":4294967295"),bin)));
 assert(!parse(glb(edit("\"count\":3","\"count\":1025"),bin)));
 assert(!parse(glb(edit("\"componentType\":5126","\"componentType\":5126,\"sparse\":{}"),bin)));
 assert(!parse(glb(edit("\"indices\":1","\"indices\":1,\"mode\":5"),bin)));
 assert(!parse(glb(edit("\"indices\":1","\"indices\":1,\"indices\":0"),bin)));
 assert(!parse(glb(j+" garbage",bin)));
 assert(!parse(glb("{\"asset\":["+std::string(40,'[')+std::string(40,']')+"]}",bin)));
 // Large static grid, oversized GLB with padding like embedded image data.
 Bytes large;constexpr unsigned side=70,vc=side*side,ic=(side-1)*(side-1)*6;
 for(unsigned y=0;y<side;y++)for(unsigned x=0;x<side;x++){f32(large,x/69.f);f32(large,y/69.f);f32(large,0);}
 auto u16=[&](unsigned n){large.push_back(n&255);large.push_back(n>>8);};
 for(unsigned y=0;y<side-1;y++)for(unsigned x=0;x<side-1;x++){unsigned a=y*side+x;for(unsigned v:{a,a+1,a+side,a+1,a+side+1,a+side})u16(v);}
 auto bytes=large.size();large.resize(3*1024*1024);
 std::string doc="{\"asset\":{\"version\":\"2.0\"},\"buffers\":[{\"byteLength\":"+std::to_string(large.size())+"}],\"bufferViews\":[{\"buffer\":0,\"byteLength\":"+std::to_string(vc*12)+"},{\"buffer\":0,\"byteOffset\":"+std::to_string(vc*12)+",\"byteLength\":"+std::to_string(ic*2)+"}],\"accessors\":[{\"bufferView\":0,\"componentType\":5126,\"count\":"+std::to_string(vc)+",\"type\":\"VEC3\"},{\"bufferView\":1,\"componentType\":5123,\"count\":"+std::to_string(ic)+",\"type\":\"SCALAR\"}],\"nodes\":[{\"mesh\":0}],\"meshes\":[{\"primitives\":[{\"attributes\":{\"POSITION\":0},\"indices\":1}]}]}";
 auto full=glb(doc,large);
 assert(importer.prepare(full.data(),unsigned(full.size()))&&detailed.parse(importer));
 assert(detailed.vertices==vc&&detailed.triangles==ic/3&&!detailed.hasUV);
 assert(parse(full)&&importer.reduced&&validMesh(m)&&m.vertices<=1024&&m.triangles<=2048&&m.triangles>100);
 auto malformed=glb(doc,large);
 malformed[malformed.size()-large.size()+bytes-2]=255;
 malformed[malformed.size()-large.size()+bytes-1]=255;
 assert(importer.prepare(malformed.data(),unsigned(malformed.size()))&&!detailed.parse(importer));
 large[bytes-2]=255;large[bytes-1]=255;
 assert(!parse(glb(doc,large))&&!importer.reduced);
 assert(parse(b)&&!importer.reduced);library.count=1;library.meshes[0]=m;
 Scene s{};demo(s);assert(instantiate(s,library,2));s.obj[s.selected].material=2;
 assert(bundle.pack(s,library)&&bundle.unpack(bundle.bytes(),restored)&&restored.count==1);
 assert(bundle.loaded.obj[s.selected].material==2&&validMesh(restored.meshes[0]));
 puts("glTF geometry: GLB, embedded URI, malformed input, bounds and project roundtrip passed");
}
