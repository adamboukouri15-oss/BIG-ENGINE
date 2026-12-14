#pragma once
#include "core.h"
// A session clip stores absolute transform poses, not object IDs or scene changes.
struct AnimPose {float x,y,z,sx,sy,sz,yaw;};
struct AnimClip {
 static constexpr unsigned slots=5, interval=30, duration=120;
 AnimPose pose[slots]{};
 unsigned mask=0, frame=0;
 bool loop=true;
 bool capture(unsigned slot,const Object&o){
  if(slot>=slots||!finiteRange(o.x,1000)||!finiteRange(o.y,1000)||!finiteRange(o.z,1000)||!finiteRange(o.angle,36000)||
     !(o.sx>=.1f&&o.sx<=30&&o.sy>=.1f&&o.sy<=30&&o.sz>=.1f&&o.sz<=30))return false;
  pose[slot]={o.x,o.y,o.z,o.sx,o.sy,o.sz,o.angle};mask|=1u<<slot;return true;
 }
 bool has(unsigned i)const{return i<slots&&(mask&(1u<<i));}
 bool ready()const{return (mask&(mask-1))!=0;}
 void clear(){mask=frame=0;}
 static float lerp(float a,float b,float t){return a+(b-a)*t;}
 static float angle(float a,float b,float t){
  float d=b-a;while(d>180)d-=360;while(d< -180)d+=360;
  float r=a+d*t;while(r>360)r-=360;while(r<0)r+=360;return r;
 }
 bool sample(unsigned tick,Object&o)const{
  if(!mask)return false;if(tick>duration)tick=duration;
  unsigned lo=slots,hi=slots;
  for(unsigned i=0;i<slots;i++)if(has(i)){
   if(i*interval<=tick)lo=i;
   if(i*interval>=tick&&hi==slots)hi=i;
  }
  if(lo==slots)lo=hi;if(hi==slots)hi=lo;
  float t=lo==hi?0.f:float(tick-lo*interval)/float((hi-lo)*interval);
  auto&a=pose[lo];auto&b=pose[hi];
  o.x=lerp(a.x,b.x,t);o.y=lerp(a.y,b.y,t);o.z=lerp(a.z,b.z,t);
  o.sx=lerp(a.sx,b.sx,t);o.sy=lerp(a.sy,b.sy,t);o.sz=lerp(a.sz,b.sz,t);
  o.angle=angle(a.yaw,b.yaw,t);return true;
 }
 void advance(unsigned ticks){
  if(ticks>duration)ticks=duration;
  unsigned next=frame+ticks;
  frame=loop?next%(duration+1):next>duration?duration:next;
 }
};

// Fixed 156-byte wire format: NVA1, version, mask, loop, then five poses.
// Frame cursor is not persisted. Inactive keys are canonical zeroes.
struct AnimFile {
 unsigned magic,version,mask,loop;
 AnimPose pose[5];
 static constexpr unsigned tag=0x3141564e;
 bool pack(const AnimClip& clip){
  if(!clip.mask||clip.mask>31)return false;
  *this={};magic=tag;version=1;mask=clip.mask;loop=clip.loop?1:0;
  for(unsigned i=0;i<5;i++)if(clip.has(i))pose[i]=clip.pose[i];
  AnimClip checked;return unpack(checked);
 }
 bool unpack(AnimClip& dest)const{
  if(magic!=tag||version!=1||!mask||mask>31||loop>1)return false;
  AnimClip next;next.loop=loop!=0;
  for(unsigned i=0;i<5;i++){
   auto&p=pose[i];
   if(mask&(1u<<i)){
    Object o{};o.x=p.x;o.y=p.y;o.z=p.z;o.sx=p.sx;o.sy=p.sy;o.sz=p.sz;o.angle=p.yaw;
    if(!next.capture(i,o))return false;
   }else if(p.x!=0||p.y!=0||p.z!=0||p.sx!=0||p.sy!=0||p.sz!=0||p.yaw!=0)return false;
  }
  dest=next;return true;
 }
};
static_assert(sizeof(AnimPose)==28&&sizeof(AnimFile)==156,"Unexpected NVA1 layout");
