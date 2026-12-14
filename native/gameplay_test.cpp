#include "gameplay.h"
#include <cassert>
#include <cstdio>
static Scene s;static PhysicsWorld w;static GameSession g;
int main(){
 startGame(g,s,w);assert(valid(s)&&g.active&&g.total==5&&s.count==13);
 for(int i=0;i<20;i++)gameTick(g,s,w,{false,true,false,false,false});assert(s.obj[0].x>1);
 for(int i=0;i<200;i++)gameTick(g,s,w,{false,true,false,false,false});assert(s.obj[0].x<=5.651f);
 startGame(g,s,w);gameTick(g,s,w,{false,false,false,false,true});assert(s.obj[0].y>.5f);for(int i=0;i<120;i++)gameTick(g,s,w,{false,false,false,false,true});assert(s.obj[0].y<.501f);
 startGame(g,s,w);for(int i=0;i<60;i++)gameTick(g,s,w,{false,false,false,true,false});assert(g.collected==1&&s.count==12);
 for(int j=0;j<5&&s.count>g.firstGem;j++){s.obj[0].x=s.obj[g.firstGem].x;s.obj[0].z=s.obj[g.firstGem].z;gameTick(g,s,w,{});}
 assert(g.won&&g.collected==5&&valid(s));unsigned ticks=g.ticks;gameTick(g,s,w,{});assert(g.ticks==ticks);
 startGame(g,s,w);assert(!g.won&&!g.collected&&g.total==5);puts("Gameplay: movement, boundary collision, jump, collection, win, restart passed");
}
