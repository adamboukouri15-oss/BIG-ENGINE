#pragma once
#include "skeleton.h"
// Model-space bind positions, two normalized weights, inverse rigid bind transforms.
// A compact generated demo mesh; imported skin data is not handled here.
struct SkinVertex {Vec bind;unsigned a,b;float weightA;};
struct SkinFace {unsigned short index[3];};
inline Vec skinSub(Vec a,Vec b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
inline Vec skinScale(Vec a,float k){return {a.x*k,a.y*k,a.z*k};}
inline float skinDot(Vec a,Vec b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline Vec skinInverse(const RigJoint& j,Vec v){
 auto d=skinSub(v,j.point);return {skinDot(d,j.basis.x),skinDot(d,j.basis.y),skinDot(d,j.basis.z)};
}
inline Vec skinJoint(const RigJoint& bind,const RigJoint& posed,Vec v){
 return rigAdd(posed.point,rigTransform(posed.basis,skinInverse(bind,v)));
}
struct DemoSkin {
 static constexpr unsigned maxVertices=256,maxFaces=512;
 unsigned vertices=0,faces=0,bones=0;
 SkinVertex vertex[maxVertices]{};
 SkinFace face[maxFaces]{};
 RigJoint bind[Skeleton::maxBones]{};
 bool deform(const RigJoint* posed,unsigned count,Vec* out,unsigned capacity)const{
  if(!posed||!out||!bones||bones>Skeleton::maxBones||count!=bones||!vertices||vertices>maxVertices||capacity<vertices||faces>maxFaces)return false;
  for(unsigned i=0;i<vertices;i++){
   auto&v=vertex[i];
   if(v.a>=bones||v.b>=bones||!(v.weightA>=0&&v.weightA<=1)||!Skeleton::boundedVec(v.bind,100))return false;
  }
  for(unsigned i=0;i<faces;i++)for(unsigned j:face[i].index)if(j>=vertices)return false;
  for(unsigned i=0;i<vertices;i++){
   auto&v=vertex[i];auto a=skinJoint(bind[v.a],posed[v.a],v.bind),b=skinJoint(bind[v.b],posed[v.b],v.bind);
   out[i]=rigAdd(skinScale(a,v.weightA),skinScale(b,1-v.weightA));
  }
  return true;
 }
 bool generate(const Skeleton& rest){
  vertices=faces=bones=0;
  if(rest.count!=15||!rest.evaluate(bind,Skeleton::maxBones,{0,0,0},0))return false;
  bones=rest.count;
  // Three square rings along each bone, sharing blended weights at joints.
  // 14 segments * 12 vertices and 20 triangles, bounded.
  for(unsigned i=1;i<bones;i++){
   unsigned parent=unsigned(rest.bone[i].parent);
   Vec start=bind[parent].point,end=bind[i].point,d=skinSub(end,start);
   bool mostlyX=ab(d.x)>ab(d.y);
   float radius=i==1?.20f:i==2?.16f:(i==3||i==6||i==9||i==12)?.11f:.085f;
   Vec u=mostlyX?Vec{0,radius,0}:Vec{radius,0,0};
   Vec v={0,0,radius};
   unsigned base=vertices;
   if(base+12>maxVertices||faces+20>maxFaces)return false;
   for(unsigned ring=0;ring<3;ring++){
    float t=ring*.5f;Vec center=rigAdd(start,skinScale(d,t));
    for(unsigned k=0;k<4;k++){
     Vec offset=rigAdd(skinScale(u,k==0||k==3?-1.f:1.f),skinScale(v,k<2?-1.f:1.f));
     vertex[vertices++]={rigAdd(center,offset),parent,i,1-t};
    }
   }
   auto tri=[&](unsigned a,unsigned b,unsigned c){face[faces++]={{(unsigned short)(base+a),(unsigned short)(base+b),(unsigned short)(base+c)}};};
   for(unsigned r=0;r<2;r++)for(unsigned k=0;k<4;k++){unsigned a=r*4+k,b=r*4+(k+1)%4;tri(a,b,b+4);tri(a,b+4,a+4);}
   tri(0,2,1);tri(0,3,2);tri(8,9,10);tri(8,10,11);
  }
  return true;
 }
};
