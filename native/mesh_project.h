#pragma once
#include "assets.h"
#include "scene_store.h"

// BIG8 and BGM1 are unchanged for legacy projects. BGM2 adds a bounded MAT1
// trailer after referenced meshes, without changing the original record layout.
struct MeshProject {
  LegacyScene scene;
  unsigned format,count;
  Mesh meshes[MaxMeshes];
  unsigned tail[130]; // capacity for MAT1, object count, and 128 preset indices
  unsigned length;
  Scene loaded;
  static constexpr unsigned capacity(){return sizeof(LegacyScene)+8+MaxMeshes*sizeof(Mesh)+130*4;}
  unsigned bytes() const {return length;}
  unsigned meshEnd()const{return sizeof(LegacyScene)+8+count*sizeof(Mesh);}
  void put(unsigned pos,unsigned value){
    auto* b=reinterpret_cast<unsigned char*>(this);
    for(unsigned i=0;i<4;i++)b[pos+i]=static_cast<unsigned char>(value>>(8*i));
  }
  unsigned get(unsigned pos)const{
    const auto* b=reinterpret_cast<const unsigned char*>(this);
    unsigned v=0;for(unsigned i=0;i<4;i++)v|=unsigned(b[pos+i])<<(8*i);return v;
  }
  bool pack(const Scene& s,const Library& lib){
    if(lib.count>MaxMeshes||!valid(s,1+lib.count)||meshCost(s,lib)>MeshBudget)return false;
    scene.pack(s);format=0x314d4742;count=0;
    unsigned ids[MaxMeshes]={};bool materials=false;
    for(unsigned i=0;i<s.count;i++){
      materials=materials||s.obj[i].material!=0;
      auto& id=scene.obj[i].kind;
      if(id<2)continue;
      unsigned k=id-2;
      if(!ids[k]){
        auto& m=lib.meshes[k];if(!validMesh(m))return false;
        ids[k]=count+2;meshes[count++]=m;
      }
      id=ids[k];
    }
    length=count?meshEnd():sizeof(LegacyScene);
    if(materials){
      format=0x324d4742;
      unsigned p=meshEnd();put(p,0x3154414d);put(p+4,s.count);
      for(unsigned i=0;i<s.count;i++)put(p+8+4*i,s.obj[i].material);
      length=p+8+4*s.count;
    }
    return true;
  }
  bool unpack(unsigned size,Library& lib){
    if(size<sizeof(LegacyScene)||size>capacity())return false;
    if(size==sizeof(LegacyScene))count=0;
    else if(size<sizeof(LegacyScene)+8||count>MaxMeshes||
       (format!=0x314d4742&&format!=0x324d4742))return false;
    if(!scene.unpack(loaded,1+count))return false;
    if(size!=sizeof(LegacyScene)){
      unsigned p=meshEnd();
      if(format==0x314d4742){if(!count||size!=p)return false;}
      else{
        if(size!=p+8+4*loaded.count||get(p)!=0x3154414d||get(p+4)!=loaded.count)return false;
        for(unsigned i=0;i<loaded.count;i++){auto m=get(p+8+4*i);if(m>4)return false;loaded.obj[i].material=m;}
      }
    }
    unsigned cost=0;
    for(unsigned i=0;i<count;i++)if(!validMesh(meshes[i]))return false;
    for(unsigned i=0;i<loaded.count;i++)if(loaded.obj[i].kind>=2)cost+=meshes[loaded.obj[i].kind-2].triangles;
    if(cost>MeshBudget)return false;
    lib.count=count;for(unsigned i=0;i<count;i++)lib.meshes[i]=meshes[i];
    length=size;return true;
  }
};
static_assert(__builtin_offsetof(MeshProject,length)==MeshProject::capacity(),"disk buffer bounds");
