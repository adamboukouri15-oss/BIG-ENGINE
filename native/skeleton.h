#pragma once
#include "render_math.h"
// Parent-first local rigid transforms. No mesh weights or serialized pointers.
struct RigBasis {Vec x,y,z;};
inline Vec rigTransform(const RigBasis& b,Vec v){
 return {b.x.x*v.x+b.y.x*v.y+b.z.x*v.z,b.x.y*v.x+b.y.y*v.y+b.z.y*v.z,b.x.z*v.x+b.y.z*v.y+b.z.z*v.z};
}
inline Vec rigAdd(Vec a,Vec b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
inline RigBasis rigCompose(const RigBasis&a,const RigBasis&b){
 return {rigTransform(a,b.x),rigTransform(a,b.y),rigTransform(a,b.z)};
}
inline RigBasis rigRotation(Vec e){
 float x=sn(e.x),X=cs(e.x),y=sn(e.y),Y=cs(e.y),z=sn(e.z),Z=cs(e.z);
 RigBasis rx={{1,0,0},{0,X,x},{0,-x,X}},ry={{Y,0,-y},{0,1,0},{y,0,Y}},rz={{Z,z,0},{-z,Z,0},{0,0,1}};
 return rigCompose(ry,rigCompose(rx,rz));
}
struct RigBone {int parent;Vec offset,rotation;};
struct RigJoint {Vec point;RigBasis basis;};
struct Skeleton {
 static constexpr unsigned maxBones=32;
 unsigned count=0;
 RigBone bone[maxBones]{};
 static bool boundedVec(Vec p,float limit){return finiteRange(p.x,limit)&&finiteRange(p.y,limit)&&finiteRange(p.z,limit);}
 bool valid()const{
  if(!count||count>maxBones)return false;
  for(unsigned i=0;i<count;i++){
   auto&b=bone[i];
   if((i==0?b.parent!=-1:b.parent<0||b.parent>=int(i))||!boundedVec(b.offset,30)||!boundedVec(b.rotation,360))return false;
  }
  return true;
 }
 bool evaluate(RigJoint* out,unsigned capacity,Vec origin,float yaw)const{
  if(!out||capacity<count||!valid()||!boundedVec(origin,1000)||!finiteRange(yaw,36000))return false;
  auto root=rigRotation({0,yaw,0});
  for(unsigned i=0;i<count;i++){
   auto&b=bone[i];auto local=rigRotation(b.rotation);
   if(b.parent<0)out[i]={rigAdd(origin,rigTransform(root,b.offset)),rigCompose(root,local)};
   else {auto&p=out[b.parent];out[i]={rigAdd(p.point,rigTransform(p.basis,b.offset)),rigCompose(p.basis,local)};}
  }
  return true;
 }
 void humanoid(){
  count=15;
  const RigBone demo[15]={
   {-1,{0,0,0},{}}, {0,{0,.45f,0},{}}, {1,{0,.42f,0},{}},
   {1,{-.28f,.3f,0},{}},{3,{-.38f,0,0},{}},{4,{-.33f,0,0},{}},
   {1,{.28f,.3f,0},{}},{6,{.38f,0,0},{}},{7,{.33f,0,0},{}},
   {0,{-.19f,-.08f,0},{}},{9,{0,-.48f,0},{}},{10,{0,-.48f,.09f},{}},
   {0,{.19f,-.08f,0},{}},{12,{0,-.48f,0},{}},{13,{0,-.48f,.09f},{}}
  };
  for(unsigned i=0;i<count;i++)bone[i]=demo[i];
 }
 void rest(){for(unsigned i=0;i<count&&i<maxBones;i++)bone[i].rotation={0,0,0};}
 bool walk(unsigned tick){
  if(count!=15||!valid())return false;
  rest();
  float phase=float(tick%60)*6, swing=sn(phase),bend=sn(phase+90);
  bone[1].rotation.y=8*swing;
  bone[3].rotation={-25*swing,0,65};bone[6].rotation={25*swing,0,-65};
  bone[4].rotation.x=-12;bone[7].rotation.x=-12;
  bone[9].rotation.x=28*swing;bone[12].rotation.x=-28*swing;
  bone[10].rotation.x=bend>0?30*bend:0;bone[13].rotation.x=bend<0?-30*bend:0;
  return true;
 }
};
