#include "core.h"
#include <cassert>
#include <cstdio>
int main(){Scene s={};demo(s);assert(valid(s)&&s.count==3);Scene original=s;for(int i=0;i<300;i++)step(s,1.f/60);assert(s.obj[0].y==.5f&&s.obj[0].vy==0);assert(original.obj[0].y==3);erase(s);assert(s.count==2&&valid(s));while(s.count<128)assert(add(s,0));assert(!add(s,0)&&valid(s));s.obj[0].sx=0;assert(!valid(s));demo(s);s.obj[0].x=0;s.obj[0].z=-2;for(int i=0;i<300;i++)step(s,1.f/60);assert(s.obj[0].y>1.19f&&s.obj[0].y<1.21f);puts("7 core checks passed");}
