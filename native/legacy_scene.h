#pragma once
#include "core.h"
// The legacy BIG8 record is frozen: new runtime attributes never change it.
struct LegacyObject {
 float x,y,z,sx,sy,sz,r,g,b,angle,vy;
 unsigned kind,dynamic;
};
struct LegacyScene {
 unsigned magic,count,selected;
 LegacyObject obj[128];
 void pack(const Scene& s) {
  magic=s.magic;count=s.count;selected=s.selected;
  for(unsigned i=0;i<128;i++){
   obj[i]={};
   if(i<s.count){const auto& o=s.obj[i];obj[i]={o.x,o.y,o.z,o.sx,o.sy,o.sz,o.r,o.g,o.b,o.angle,o.vy,o.kind,o.dynamic};}
  }
 }
 bool unpack(Scene& s,unsigned maxKind) const{
  if(count>128)return false;
  s.magic=magic;s.count=count;s.selected=selected;
  for(unsigned i=0;i<128;i++){
   s.obj[i]={};
   if(i<count){const auto& o=obj[i];s.obj[i]={o.x,o.y,o.z,o.sx,o.sy,o.sz,o.r,o.g,o.b,o.angle,o.vy,o.kind,o.dynamic,0};}
  }
  return valid(s,maxKind);
 }
};
static_assert(sizeof(LegacyObject)==52&&sizeof(LegacyScene)==6668,"BIG8 layout");
