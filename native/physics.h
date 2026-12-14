#pragma once
#include "render_math.h"
// Runtime state is separate from the unchanged .bign scene layout.
struct PhysicsSettings{float gravity=9.81f,friction=5.f,bounce=0.f;};
struct PhysicsBody{float v[3];bool grounded,sensor;};
struct PhysicsWorld{PhysicsBody body[128];float half[128][3];unsigned contacts=0,pairTests=0,triggerPairs=0,dynamicCount=0;};
inline float physClamp(float v,float lo,float hi){return v<lo?lo:v>hi?hi:v;}
inline float coord(const Object&o,unsigned a){return a==0?o.x:a==1?o.y:o.z;}
inline float& coordRef(Object&o,unsigned a){return a==0?o.x:a==1?o.y:o.z;}
// Conservative world AABB of the rendered yaw-rotated box. Cache once per tick.
inline void colliderHalf(const Object&o,float (&h)[3]){
 float s=o.angle==0?0:ab(sn(o.angle)),c=o.angle==0?1:ab(cs(o.angle));
 h[0]=.5f*(c*o.sx+s*o.sz);h[1]=.5f*o.sy;h[2]=.5f*(s*o.sx+c*o.sz);
}
inline bool setSensor(PhysicsWorld&w,const Scene&s,unsigned i,bool enabled){if(i>=s.count||s.obj[i].dynamic)return false;w.body[i].sensor=enabled;return true;}
inline bool colliderOverlap(const Object&a,const Object&b){float x[3],y[3];colliderHalf(a,x);colliderHalf(b,y);for(unsigned k=0;k<3;k++)if(ab(coord(a,k)-coord(b,k))>=x[k]+y[k])return false;return true;}
inline unsigned overlapQuery(const Scene&s,const Object&box,unsigned*ids,unsigned capacity,unsigned ignore=~0u){unsigned n=0;if(!ids||s.count>128)return 0;for(unsigned i=0;i<s.count&&n<capacity;i++)if(i!=ignore&&colliderOverlap(box,s.obj[i]))ids[n++]=i;return n;}
inline float invMass(const Object&o){return o.dynamic?1.f/physClamp(o.sx*o.sy*o.sz,.25f,100.f):0.f;}
inline void resetPhysics(PhysicsWorld&w,Scene&s){w.contacts=w.pairTests=w.triggerPairs=w.dynamicCount=0;for(unsigned i=0;i<128;i++){w.body[i]={{0,0,0},false,false};w.half[i][0]=w.half[i][1]=w.half[i][2]=0;}for(unsigned i=0;i<s.count;i++)s.obj[i].vy=0;}
inline bool pushBody(PhysicsWorld&w,const Scene&s,unsigned i,unsigned axis,float speed){if(i>=s.count||axis>2||!s.obj[i].dynamic||!finiteRange(speed,40))return false;w.body[i].v[axis]=physClamp(w.body[i].v[axis]+speed,-40,40);return true;}
inline bool overlapsOtherAxes(const PhysicsWorld&w,const Scene&s,unsigned i,unsigned j,unsigned axis){for(unsigned k=0;k<3;k++)if(k!=axis&&ab(coord(s.obj[i],k)-coord(s.obj[j],k))>=w.half[i][k]+w.half[j][k]-.0001f)return false;return true;}
// Support is evaluated after movement so a body leaving a ledge is airborne.
inline bool supported(const PhysicsWorld&w,const Scene&s,unsigned i){
 const auto&o=s.obj[i];
 if(w.body[i].v[1]>.0001f)return false;
 if(ab(o.y-w.half[i][1])<.0002f)return true;
 for(unsigned j=0;j<s.count;j++){
  if(i==j||w.body[j].sensor)continue;
  float gap=o.y-w.half[i][1]-s.obj[j].y-w.half[j][1];
  if(ab(gap)<.0002f&&overlapsOtherAxes(w,s,i,j,1))return true;
 }
 return false;
}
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
  if(i==j||w.body[j].sensor)continue;const Object&b=s.obj[j];
  float separation=(coord(b,a)-old)*direction-w.half[i][a]-w.half[j][a];
  if(separation<-.0001f||separation>travel)continue;
  ++w.pairTests;if(!overlapsOtherAxes(w,s,i,j,a))continue;
  if(separation>=-.0001f&&separation<=travel){travel=separation>0?separation:0;hit=(int)j;}
 }
 if(a==1&&direction<0){float floorGap=old-w.half[i][1];if(floorGap<=travel){travel=floorGap>0?floorGap:0;hit=-2;}}
 float next=physClamp(old+direction*travel,-1000,1000);coordRef(o,a)=next;
 if(hit==-2){body.grounded=true;body.v[a]=ab(v)>.8f?-v*cfg.bounce:0.f;w.contacts++;}
 else if(hit>=0){if(a==1&&direction<0)body.grounded=true;pairImpulse(w,s,i,(unsigned)hit,a,direction,cfg.bounce);w.contacts++;}
 else if(next!=old+direction*travel)body.v[a]=0;
}
inline void separatePairs(PhysicsWorld&w,Scene&s){
 // Bounded correction for objects already intersecting at the start of Play.
 for(unsigned i=0;i<s.count;i++)for(unsigned j=i+1;j<s.count;j++){
  Object&a=s.obj[i];Object&b=s.obj[j];if(w.body[i].sensor||w.body[j].sensor||(!a.dynamic&&!b.dynamic))continue;float ia=invMass(a),ib=invMass(b);++w.pairTests;
  float overlap[3];bool touching=true;for(unsigned k=0;k<3;k++){overlap[k]=w.half[i][k]+w.half[j][k]-ab(coord(a,k)-coord(b,k));if(overlap[k]<=.0001f)touching=false;}if(!touching)continue;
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
 if(!(dt>0&&dt<=.05f)||s.count>128||!(cfg.gravity>=0&&cfg.gravity<=40&&cfg.friction>=0&&cfg.friction<=40&&cfg.bounce>=0&&cfg.bounce<=1))return;
 w.contacts=w.pairTests=w.triggerPairs=w.dynamicCount=0;
 for(unsigned i=0;i<s.count;i++){colliderHalf(s.obj[i],w.half[i]);if(s.obj[i].dynamic)++w.dynamicCount;}
 if(!w.dynamicCount)return;
 for(int sub=0;sub<2;sub++){
  float t=dt*.5f;
  for(unsigned i=0;i<s.count;i++){if(!s.obj[i].dynamic)continue;Object&o=s.obj[i];auto&b=w.body[i];b.grounded=false;
   if(o.y<w.half[i][1]){o.y=w.half[i][1];if(b.v[1]<0)b.v[1]=0;}
   b.v[1]=physClamp(b.v[1]-cfg.gravity*t,-40,40);
   sweepAxis(w,s,i,1,t,cfg);sweepAxis(w,s,i,0,t,cfg);sweepAxis(w,s,i,2,t,cfg);
   b.grounded=supported(w,s,i);
   if(b.grounded){float damp=physClamp(1-cfg.friction*t,0,1);b.v[0]*=damp;b.v[2]*=damp;}
  }
  separatePairs(w,s);
  for(unsigned i=0;i<s.count;i++)if(s.obj[i].dynamic){Object&o=s.obj[i];auto&b=w.body[i];if(o.y<w.half[i][1]){o.y=w.half[i][1];if(b.v[1]<0)b.v[1]=0;}b.grounded=supported(w,s,i);o.vy=b.v[1];}
 } // Report current sensor/dynamic overlap pairs after the last substep.
 for(unsigned i=0;i<s.count;i++)if(s.obj[i].dynamic)
  for(unsigned j=0;j<s.count;j++)if(w.body[j].sensor){
   bool hit=true;for(unsigned k=0;k<3;k++)if(ab(coord(s.obj[i],k)-coord(s.obj[j],k))>=w.half[i][k]+w.half[j][k])hit=false;
   if(hit)++w.triggerPairs;
  }
}
