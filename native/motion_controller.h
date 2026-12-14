#pragma once
#include "skeleton.h"
// Demo locomotion controller. Transition from the current pose even if interrupted.
enum class Motion:unsigned {idle,walk,run};
struct MotionController {
 Motion state=Motion::idle;
 unsigned phase=0,elapsed=12;
 static constexpr unsigned blendTicks=12;
 Vec from[Skeleton::maxBones]{};
 bool validMode(Motion m)const{return unsigned(m)<=unsigned(Motion::run);}
 bool sample(Skeleton& rig,Motion mode,unsigned tick)const{
  if(!validMode(mode)||rig.count!=15||!rig.valid())return false;
  if(mode==Motion::walk)return rig.walk(tick);
  if(mode==Motion::run){
   if(!rig.walk((tick%60)*2))return false;
   float swing=sn(float(tick%30)*12),bend=sn(float(tick%30)*12+90);
   rig.bone[1].rotation.x=12;
   rig.bone[3].rotation={-52*swing,0,78};rig.bone[6].rotation={52*swing,0,-78};
   rig.bone[4].rotation.x=rig.bone[7].rotation.x=-55;
   rig.bone[9].rotation.x=50*swing;rig.bone[12].rotation.x=-50*swing;
   rig.bone[10].rotation.x=bend>0?65*bend:0;rig.bone[13].rotation.x=bend<0?-65*bend:0;
   return true;
  }
  rig.rest();
  float breath=sn(float(tick%120)*3);
  rig.bone[1].rotation.x=2*breath;
  rig.bone[3].rotation.z=72+breath;rig.bone[6].rotation.z=-72-breath;
  rig.bone[4].rotation.x=rig.bone[7].rotation.x=-8;
  return true;
 }
 bool reset(Skeleton& rig,Motion mode){
  if(!sample(rig,mode,0))return false;
  state=mode;phase=0;elapsed=blendTicks;return true;
 }
 bool request(const Skeleton& rig,Motion mode){
  if(!validMode(mode)||rig.count!=15||!rig.valid())return false;
  if(mode==state)return true;
  for(unsigned i=0;i<rig.count;i++)from[i]=rig.bone[i].rotation;
  state=mode;phase=0;elapsed=0;return true;
 }
 bool advance(Skeleton& rig,unsigned ticks){
  if(ticks>6||!validMode(state)||elapsed>blendTicks)return false;
  if(!ticks)return true;
  unsigned next=(phase+ticks)%120;
  if(!sample(rig,state,next))return false;
  phase=next;elapsed=elapsed+ticks>blendTicks?blendTicks:elapsed+ticks;
  float t=float(elapsed)/blendTicks;t=t*t*(3-2*t);
  if(elapsed<blendTicks)for(unsigned i=0;i<rig.count;i++){
   Vec a=from[i],b=rig.bone[i].rotation;
   rig.bone[i].rotation={a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t,a.z+(b.z-a.z)*t};
  }
  return true;
 }
};
