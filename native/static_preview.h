#pragma once
#include "gltf_skin.h"
namespace novaGltf {
// A transient, full-detail static preview. Never changes the scene library
// or the legacy BGM disk record. Bounded arrays are allocated statically.
struct StaticPreview {
 static constexpr unsigned maxVertices=16384,maxTriangles=16384;
 struct UV{float u,v;};
 unsigned vertices=0,triangles=0;
 bool hasUV=false;
 Vec points[maxVertices];
 UV uv[maxVertices];
 Triangle faces[maxTriangles];
 bool parse(Importer&s){
  vertices=triangles=0;hasUV=false;
  auto&j=s.j;
  int nodes=j.field(0,"nodes"),node=j.item(nodes,0),meshes=j.field(0,"meshes"),mesh=j.item(meshes,0);
  int primitives=j.field(mesh,"primitives"),p=j.item(primitives,0),attrs=j.field(p,"attributes");
  unsigned id,mode,pos;
  if(node<0||j.item(nodes,1)>=0||mesh<0||j.item(meshes,1)>=0||p<0||j.item(primitives,1)>=0||
    !j.absent(0,"skins")||!j.absent(0,"animations")||!j.absent(node,"children")||!j.absent(node,"skin")||
    !ImportedSkin::identityNode(j,node)||!j.uintField(node,"mesh",id)||id||
    !j.absent(p,"targets")||!j.absent(p,"extensions")||!j.absent(attrs,"JOINTS_0")||!j.absent(attrs,"WEIGHTS_0")||
    !j.uintField(p,"mode",mode,4)||mode!=4||!j.uintField(attrs,"POSITION",pos))return false;
  Access a{},b{},t{};
  if(!s.access(pos,true,a,maxVertices))return false;
  int index=j.field(p,"indices"),tex=j.field(attrs,"TEXCOORD_0");
  if(index!=-1&&(!j.uintAt(index,id)||!s.access(id,false,b,maxTriangles*3)))return false;
  unsigned n=index==-1?a.count:b.count;
  if(!n||n%3||n/3>maxTriangles)return false;
  if(tex!=-1&&(!j.uintAt(tex,id)||!ImportedSkin::access(s,id,"VEC2",2,maxVertices,t)||t.component!=5126||t.count!=a.count))return false;
  Vec lo{},hi{};
  auto bound=[](float v,float&l,float&h){if(v<l)l=v;if(v>h)h=v;};
  for(unsigned i=0;i<a.count;i++){
   auto*q=a.p+i*a.stride;Vec v={readFloat(q),readFloat(q+4),readFloat(q+8)};
   if(!finiteRange(v.x,1000000)||!finiteRange(v.y,1000000)||!finiteRange(v.z,1000000))return false;
   if(!i)lo=hi=v;
   bound(v.x,lo.x,hi.x);bound(v.y,lo.y,hi.y);bound(v.z,lo.z,hi.z);points[i]=v;
   if(tex!=-1){auto*r=t.p+i*t.stride;UV w={readFloat(r),readFloat(r+4)};
    if(!finiteRange(w.u,10000)||!finiteRange(w.v,10000))return false;uv[i]=w;}
  }
  for(unsigned i=0;i<n;i+=3){
   unsigned x[3];for(unsigned k=0;k<3;k++){x[k]=index==-1?i+k:readLE(b.p+(i+k)*b.stride,b.stride);if(x[k]>=a.count)return false;}
   if(x[0]==x[1]||x[1]==x[2]||x[0]==x[2])return false;
   faces[i/3]={{(unsigned short)x[0],(unsigned short)x[1],(unsigned short)x[2]}};
  }
  float w=hi.x-lo.x,h=hi.y-lo.y,d=hi.z-lo.z,longest=w>h?w:h;if(d>longest)longest=d;
  if(longest<.00001f)return false;
  // Uniform fit to the viewport, preserve proportions and ground the model.
  for(unsigned i=0;i<a.count;i++){auto&v=points[i];v={(v.x-lo.x-w*.5f)*2/longest,(v.y-lo.y)*2/longest,(v.z-lo.z-d*.5f)*2/longest};}
  vertices=a.count;triangles=n/3;hasUV=tex!=-1;return true;
 }
};
}
