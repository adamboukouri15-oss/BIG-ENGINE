#include "mesh_project.h"
#include "editor_tools.h"
#include <cassert>
#include <cstdio>
static MeshProject project{};
static Library lib{},restored{};
static History history{};
int main(){
 Scene s{};demo(s);
 assert(project.pack(s,lib)&&project.bytes()==6668);
 assert(project.unpack(6668,restored)&&project.loaded.obj[0].material==0);
 s.obj[0].material=2;s.obj[1].material=3;
 assert(valid(s));assert(project.pack(s,lib)&&project.bytes()==6668+8+8+12);
 assert(project.unpack(project.bytes(),restored));
 assert(project.loaded.obj[0].material==2&&project.loaded.obj[1].material==3);
 unsigned size=project.bytes(),p=project.meshEnd();
 assert(!project.unpack(size-1,restored));
 project.put(p+8,5);assert(!project.unpack(size,restored));project.put(p+8,2);
 project.put(p+4,129);assert(!project.unpack(size,restored));project.put(p+4,3);
 assert(project.unpack(size,restored));
 history.record(s);assert(duplicateObject(s)&&s.obj[s.selected].material==2);
 assert(history.back(s)&&s.count==3&&s.obj[0].material==2);
 erase(s);assert(s.obj[0].material==3);
 assert(history.forward(s)&&s.count==4&&s.obj[3].material==2);
 constexpr char obj[]="v 1 0 0\nv 0 1 0\nv 0 0 1\nf 1 2 3";
 assert(parseObj(lib.meshes[0],obj,sizeof(obj)-1,L"sample.obj"));lib.count=1;
 assert(instantiate(s,lib,2));s.obj[s.selected].material=4;
 assert(project.pack(s,lib)&&project.count==1);
 assert(project.unpack(project.bytes(),restored)&&restored.count==1);
 assert(project.loaded.obj[s.selected].material==4&&project.loaded.obj[s.selected].kind==2);
 s.obj[0].material=5;assert(!valid(s,2)&&!project.pack(s,lib));
 puts("BGM2 materials: legacy projects, roundtrip, malformed trailer, mesh references, history and duplication passed");
}
