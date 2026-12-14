#pragma once
#include "runtime.h"
struct GameInput{bool left,right,forward,back,jump;};
struct GameSession{bool active=false,won=false,jumpHeld=false;unsigned collected=0,total=0,firstGem=0,ticks=0;};
inline void gameObject(Scene&s,float x,float y,float z,float sx,float sy,float sz,float r,float g,float b,unsigned kind=0,bool dynamic=false){if(s.count>=128)return;s.obj[s.count++]={x,y,z,sx,sy,sz,r,g,b,0,0,kind,(unsigned)dynamic};}
inline void startGame(GameSession&g,Scene&s,PhysicsWorld&w){
 g={};g.active=true;s.magic=MAGIC;s.count=0;s.selected=0;
 gameObject(s,0,.5f,0,.7f,1,.7f,.20f,.67f,.96f,0,true);
 gameObject(s,-6.5f,.75f,0,1,1.5f,14,.38f,.44f,.49f);
 gameObject(s,6.5f,.75f,0,1,1.5f,14,.38f,.44f,.49f);
 gameObject(s,0,.75f,-6.5f,12,1.5f,1,.38f,.44f,.49f);
 gameObject(s,0,.75f,6.5f,12,1.5f,1,.38f,.44f,.49f);
 gameObject(s,0,.5f,-2,3,1,.75f,.51f,.37f,.26f);
 gameObject(s,-3,.25f,1,1.4f,.5f,2,.40f,.48f,.38f);
 gameObject(s,3,.25f,2,1.4f,.5f,2,.40f,.48f,.38f);
 g.firstGem=s.count;
 const float spots[5][2]={{0,2},{-4,-3},{4,-3},{-4,4},{4,4}};
 for(unsigned i=0;i<5;i++)gameObject(s,spots[i][0],1.4f,spots[i][1],.45f,.45f,.45f,1,.75f,.18f,1);
 g.total=s.count-g.firstGem;resetPhysics(w,s);for(unsigned i=g.firstGem;i<s.count;i++)setSensor(w,s,i,true);w.body[0].grounded=true;
}
inline void gameTick(GameSession&g,Scene&s,PhysicsWorld&w,GameInput in){
 if(!g.active||g.won||!s.count)return;
 float x=float(in.right)-float(in.left),z=float(in.back)-float(in.forward);
 float speed=(x&&z)?2.828427f:4.f;
 w.body[0].v[0]=x*speed;w.body[0].v[2]=z*speed;
 if(in.jump&&!g.jumpHeld&&w.body[0].grounded)w.body[0].v[1]=5.f;
 g.jumpHeld=in.jump;PhysicsSettings p;p.friction=0;p.bounce=0;physicsStep(w,s,p,1.f/60);g.ticks++;
 const Object&player=s.obj[0];
 for(unsigned i=g.firstGem;i<s.count;){
  const Object&gem=s.obj[i];float dx=player.x-gem.x,dz=player.z-gem.z;
  if(dx*dx+dz*dz<.85f*.85f&&ab(player.y-gem.y)<1.65f){--s.count;if(i!=s.count){s.obj[i]=s.obj[s.count];w.body[i]=w.body[s.count];}g.collected++;}else i++;
 }
 g.won=g.collected==g.total;
}
