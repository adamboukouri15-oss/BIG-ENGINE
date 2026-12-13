#pragma once
#include "core.h"
// Runtime state is separate from the unchanged .bign scene layout.
struct PhysicsSettings{float gravity=9.81f,friction=5.f,bounce=0.f;};
struct PhysicsBody{float v[3];bool grounded;};
struct PhysicsWorld{PhysicsBody body[128];unsigned contacts=0;};
inline float physClamp(float v,float lo,float hi){return v<lo?lo:v>hi?hi:v;}
inline float coord(const Object&o,unsigned a){return a==0?o.x:a==1?o.y:o.z;}
inline float& coordRef(Object&o,unsigned a){return a==0?o.x:a==1?o.y:o.z;}
inline float halfExtent(const Object&o,unsigned a){return .5f*(a==0?o.sx:a==1?o.sy:o.sz);}
inline float invMass(const Object&o){return o.dynamic?1.f/physClamp(o.sx*o.sy*o.sz,.25f,100.f):0.f;}
inline void resetPhysics(PhysicsWorld&w,Scene&s){w.contacts=0;for(unsigned i=0;i<128;i++)w.body[i]={{0,0,0},false};for(unsigned i=0;i<s.count;i++)s.obj[i].vy=0;}
inline bool pushBody(PhysicsWorld&w,const Scene&s,unsigned i,unsigned axis,float speed){if(i>=s.count||axis>2||!s.obj[i].dynamic||!finiteRange(speed,40))return false;w.body[i].v[axis]=physClamp(w.body[i].v[axis]+speed,-40,40);return true;}
inline bool overlapsOtherAxes(const Object&a,const Object&b,unsigned axis){for(unsigned k=0;k<3;k++)if(k!=axis&&ab(coord(a,k)-coord(b,k))>=halfExtent(a,k)+halfExtent(b,k)-.0001f)return false;return true;}
inline void pairImpulse(PhysicsWorld&w,Scene&s,unsigned i,unsigned j,unsigned axis,float direction,float bounce){
 float va=w.body[i].v[axis],vb=s.obj[j].dynamic?w.body[j].v[axis]:0.f;
 float approach=(va-vb)*direction;if(approach<=0)return;
 float ia=invMass(s.obj[i]),ib=invMass(s.obj[j]);float e=approach>.8f?bounce:0.f;
 float impulse=(1+e)*approach/(ia+ib);
 w.body[i].v[axis]=physClamp(va-direction*impulse*ia,-40,40);
 if(ib>0)w.body[j].v[axis]=physClamp(vb+direction*impulse*ib,-40,40);
}
inline void sweepAxis(PhysicsWorld&w,Scene&s,unsigned i,unsigned a,float dt,const PhysicsSettings&cfg){
 Object&o=s.obj[i];PhysicsBody&body=w.body[i];float v=body.v[a],move=v*dt,old=coord(o,a);
 if(ab(move)<.000001f)return;
 float direction=move>0?1.f:-1.f;float travel=ab(move);int hit=-1;
 for(unsigned j=0;j<s.count;j++){
  if(i==j)continue;const Object&b=s.obj[j];if(!overlapsOtherAxes(o,b,a))continue;
  float separation=(coord(b,a)-old)*direction-halfExtent(o,a)-halfExtent(b,a);
  if(separation>=-.0001f&&separation<=travel){travel=separation>0?separation:0;hit=(int)j;}
 }
 if(a==1&&direction<0){float floorGap=old-halfExtent(o,1);if(floorGap<=travel){travel=floorGap>0?floorGap:0;hit=-2;}}
 float next=physClamp(old+direction*travel,-1000,1000);coordRef(o,a)=next;
 if(hit==-2){body.grounded=true;body.v[a]=ab(v)>.8f?-v*cfg.bounce:0.f;w.contacts++;}
 else if(hit>=0){if(a==1&&direction<0)body.grounded=true;pairImpulse(w,s,i,(unsigned)hit,a,direction,cfg.bounce);w.contacts++;}
 else if(next!=old+direction*travel)body.v[a]=0;
}
inline void separatePairs(PhysicsWorld&w,Scene&s){
 // Bounded correction for objects already intersecting at the start of Play.
 for(unsigned i=0;i<s.count;i++)for(unsigned j=i+1;j<s.count;j++){
  Object&a=s.obj[i];Object&b=s.obj[j];float ia=invMass(a),ib=invMass(b);if(ia+ib<=0)continue;
  float overlap[3];bool touching=true;for(unsigned k=0;k<3;k++){overlap[k]=halfExtent(a,k)+halfExtent(b,k)-ab(coord(a,k)-coord(b,k));if(overlap[k]<=.0001f)touching=false;}if(!touching)continue;
  unsigned axis=0;if(overlap[1]<overlap[axis])axis=1;if(overlap[2]<overlap[axis])axis=2;
  float sign=coord(b,axis)>=coord(a,axis)?1.f:-1.f;float correction=overlap[axis]/(ia+ib);
  if(ia>0)coordRef(a,axis)=physClamp(coord(a,axis)-sign*correction*ia,-1000,1000);
  if(ib>0)coordRef(b,axis)=physClamp(coord(b,axis)+sign*correction*ib,-1000,1000);
  // Remove inward normal velocity without injecting bounce during correction.
  if(ia>0)pairImpulse(w,s,i,j,axis,sign,0);else pairImpulse(w,s,j,i,axis,-sign,0);
  w.contacts++;
 }
}
inline void physicsStep(PhysicsWorld&w,Scene&s,const PhysicsSettings&cfg,float dt){
 if(!(dt>0&&dt<=.05f))return;w.contacts=0;
 bool active=false;
 for(unsigned i=0;i<s.count;i++)if(s.obj[i].dynamic){active=true;break;}
 if(!active)return;
 for(int sub=0;sub<2;sub++){
  float t=dt*.5f;
  for(unsigned i=0;i<s.count;i++){if(!s.obj[i].dynamic)continue;Object&o=s.obj[i];auto&b=w.body[i];b.grounded=false;
   if(o.y<halfExtent(o,1)){o.y=halfExtent(o,1);if(b.v[1]<0)b.v[1]=0;}
   b.v[1]=physClamp(b.v[1]-cfg.gravity*t,-40,40);
   sweepAxis(w,s,i,1,t,cfg);sweepAxis(w,s,i,0,t,cfg);sweepAxis(w,s,i,2,t,cfg);
   if(b.grounded){float damp=physClamp(1-cfg.friction*t,0,1);b.v[0]*=damp;b.v[2]*=damp;}
  }
  separatePairs(w,s);
  for(unsigned i=0;i<s.count;i++)if(s.obj[i].dynamic){Object&o=s.obj[i];auto&b=w.body[i];if(o.y<halfExtent(o,1)){o.y=halfExtent(o,1);if(b.v[1]<0)b.v[1]=0;}o.vy=b.v[1];}
 }
}
