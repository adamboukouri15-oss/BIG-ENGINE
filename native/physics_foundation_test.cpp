#include "physics.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <limits>
static Scene s;
static PhysicsWorld w;
static Object box(float x,float y,float z,float sx,float sy,float sz,bool dynamic,float yaw=0){
 return {x,y,z,sx,sy,sz,.5f,.5f,.5f,yaw,0,0,unsigned(dynamic),0};
}
static void reset(unsigned n){s={};s.magic=MAGIC;s.count=n;resetPhysics(w,s);}
int main(){
 PhysicsSettings p;p.gravity=p.friction=0;
 reset(2);s.obj[0]=box(0,.5f,0,1,1,1,true);s.obj[1]=box(3,.5f,0,1,1,4,false,90);
 float h[3];colliderHalf(s.obj[1],h);assert(std::fabs(h[0]-2)<.0001f&&std::fabs(h[2]-.5f)<.0001f);
 assert(pushBody(w,s,0,0,40));for(int i=0;i<60;i++)physicsStep(w,s,p,1.f/60);
 assert(s.obj[0].x>.499f&&s.obj[0].x<.501f&&w.body[0].v[0]==0);
 assert(w.body[0].grounded&&w.dynamicCount==1);
 reset(2);s.obj[0]=box(0,.5f,0,1,1,1,true);s.obj[1]=box(1,.5f,0,1,1,1,false);
 assert(!setSensor(w,s,0,true)&&!setSensor(w,s,2,true)&&setSensor(w,s,1,true));
 assert(pushBody(w,s,0,0,6));
 for(int i=0;i<10;i++)physicsStep(w,s,p,1.f/60);
 assert(s.obj[0].x>.99f&&w.triggerPairs==1&&w.contacts==0);
 unsigned ids[2]={99,99};
 assert(overlapQuery(s,s.obj[0],ids,1,0)==1&&ids[0]==1&&ids[1]==99);
 assert(overlapQuery(s,s.obj[0],ids,0)==0);
 for(int i=0;i<20;i++)physicsStep(w,s,p,1.f/60);
 assert(s.obj[0].x>2.99f&&w.triggerPairs==0);
 resetPhysics(w,s);assert(!w.body[1].sensor);
 auto before=s.obj[0].x;p.gravity=std::numeric_limits<float>::quiet_NaN();
 physicsStep(w,s,p,1.f/60);assert(s.obj[0].x==before);
 p.gravity=0;p.friction=0;
 reset(2);s.obj[0]=box(0,1.5f,0,1,1,1,true);s.obj[1]=box(0,.5f,0,2,1,2,false);
 physicsStep(w,s,p,1.f/60);assert(w.body[0].grounded);
 assert(pushBody(w,s,0,0,4));
 for(int i=0;i<30;i++)physicsStep(w,s,p,1.f/60);
 assert(s.obj[0].x>1.5f&&!w.body[0].grounded);
 reset(2);s.obj[0]=box(0,1.5f,0,1,1,1,true);s.obj[1]=box(0,.5f,0,2,1,2,false);
 assert(setSensor(w,s,1,true));physicsStep(w,s,p,1.f/60);assert(!w.body[0].grounded);
 reset(1);s.obj[0]=box(0,.5f,0,1,1,1,true);assert(pushBody(w,s,0,1,5));physicsStep(w,s,p,1.f/60);assert(!w.body[0].grounded&&s.obj[0].y>.5f);
 puts("Physics: rotated collider bounds, sensor pass-through, overlap queries and invalid settings passed");
}
