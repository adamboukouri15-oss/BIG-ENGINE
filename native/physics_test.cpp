#include "core.h"
#include "physics.h"
#include <cassert>
#include <cmath>
#include <cstdio>
static Scene s;static PhysicsWorld w;
static void box(unsigned i,float x,float y,float z,bool dynamic){s.obj[i]={x,y,z,1,1,1,.5f,.5f,.5f,0,0,0,(unsigned)dynamic};}
static void setup(unsigned n){s={};s.magic=MAGIC;s.count=n;resetPhysics(w,s);}
static void run(PhysicsSettings p,int frames){for(int i=0;i<frames;i++)physicsStep(w,s,p,1.f/60);}
int main(){
 PhysicsSettings p;setup(1);box(0,0,5,0,true);run(p,300);assert(std::fabs(s.obj[0].y-.5f)<.001f&&w.body[0].v[1]==0);
 setup(2);box(0,0,4,0,true);box(1,0,.5f,0,false);run(p,300);assert(std::fabs(s.obj[0].y-1.5f)<.001f);
 p.gravity=0; p.friction=0;setup(2);box(0,0,2,0,true);box(1,2,2,0,false);assert(pushBody(w,s,0,0,40));run(p,60);assert(s.obj[0].x<=1.001f&&s.obj[0].x>=.99f&&w.body[0].v[0]==0);
 setup(2);box(0,0,2,0,true);box(1,0,2,2,false);assert(pushBody(w,s,0,2,40));run(p,60);assert(s.obj[0].z<=1.001f&&s.obj[0].z>=.99f);
 setup(2);box(0,0,2,0,true);box(1,0,4,0,false);pushBody(w,s,0,1,40);run(p,60);assert(s.obj[0].y<=3.001f&&s.obj[0].y>=2.99f);
 setup(2);box(0,0,2,0,true);box(1,2,2,0,true);pushBody(w,s,0,0,4);run(p,60);assert(s.obj[1].x>2.1f&&w.body[1].v[0]>0);
 setup(1);box(0,0,2,0,true);p.gravity=9.81f;p.bounce=.8f;bool bounced=false;for(int i=0;i<120;i++){physicsStep(w,s,p,1.f/60);if(w.body[0].v[1]>1)bounced=true;}assert(bounced);
 setup(1);box(0,0,.5f,0,true);p.bounce=0;p.friction=12;pushBody(w,s,0,0,4);run(p,60);assert(std::fabs(w.body[0].v[0])<.01f);
 setup(1);box(0,0,.5f,0,true);p.friction=0;pushBody(w,s,0,0,4);run(p,60);assert(std::fabs(w.body[0].v[0]-4)<.001f);
 setup(1);box(0,0,2,0,false);assert(!pushBody(w,s,0,0,4));run(p,60);assert(s.obj[0].y==2);
 setup(2);box(0,0,2,0,true);box(1,.5f,2,0,false);p.gravity=0;run(p,1);assert(ab(s.obj[0].x-s.obj[1].x)>=.999f);
 assert(valid(s));std::puts("Advanced physics tests passed: ground, stacking, XYZ sweeps, dynamic response, bounce, friction, static body and overlap");
}
