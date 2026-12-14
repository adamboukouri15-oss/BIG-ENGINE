#include "mesh_project.h"
#include "editor_tools.h"
#include <cassert>
#include <cstdio>
static MeshProject package{};
static Library lib{},restored{};
static History history{};
int main(){
 Scene s{};demo(s);
 assert(package.pack(s,lib)&&package.bytes()==6668);
 assert(package.unpack(6668,restored)&&package.loaded.obj[0].material==0);
 s.obj[0].material=2;s.obj[1].material=3;
 assert(valid(s));assert(package.pack(s,lib)&&package.bytes()==6668+8+8+12);
 assert(package.unpack(package.bytes(),restored));
 assert(package.loaded.obj[0].material==2&&package.loaded.obj[1].material==3);
 unsigned size=package.bytes(),p=package.meshEnd();
 assert(!package.unpack(size-1,restored));
 package.put(p+8,5);assert(!package.unpack(size,restored));package.put(p+8,2);
 package.put(p+4,129);assert(!package.unpack(size,restored));package.put(p+4,3);
 assert(package.unpack(size,restored));
 history.record(s);assert(duplicateObject(s)&&s.obj[s.selected].material==2);
 assert(history.back(s)&&s.count==3&&s.obj[0].material==2);
 erase(s);assert(s.obj[0].material==3);
 assert(history.forward(s)&&s.count==4&&s.obj[3].material==2);
 constexpr char obj[]="v 1 0 0\nv 0 1 0\nv 0 0 1\nf 1 2 3";
 assert(parseObj(lib.meshes[0],obj,sizeof(obj)-1,L"sample.obj"));lib.count=1;
 assert(instantiate(s,lib,2));s.obj[s.selected].material=4;
 assert(package.pack(s,lib)&&package.count==1);
 assert(package.unpack(package.bytes(),restored)&&restored.count==1);
 assert(package.loaded.obj[s.selected].material==4&&package.loaded.obj[s.selected].kind==2);
 s.obj[0].material=5;assert(!valid(s,2)&&!package.pack(s,lib));
 puts("BGM2 materials: legacy projects, roundtrip, malformed trailer, mesh references, history and duplication passed");
}
