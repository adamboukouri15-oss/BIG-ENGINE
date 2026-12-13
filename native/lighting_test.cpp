#include "core.h"
#include "render_math.h"
#include "lighting.h"
#include <cassert>
#include <cmath>
#include <cstdio>
int main(){Scene s={};demo(s);Object o=s.obj[0];o.x=o.y=o.z=0;o.r=o.g=o.b=1;Vec top[4]={{-1,1,-1},{-1,1,1},{1,1,1},{1,1,-1}},bottom[4]={{-1,-1,-1},{1,-1,-1},{1,-1,1},{-1,-1,1}};for(unsigned i=0;i<3;i++){Light l=lightPreset(i);assert(std::fabs(dot3(l.dir,l.dir)-1)<.001f);Vec a=faceLight(o,top,4,l),b=faceLight(o,bottom,4,l);assert(a.x>b.x&&a.x<=1&&b.x>=0);Vec q=groundShadow({1,2,3},l);assert(q.y==0&&std::fabs(q.x-(1-2*l.dir.x/l.dir.y))<.001f);}Vec n=unit3({0,0,0});assert(n.y==1);applyColor(o,0x008040ff);assert(color24(o.r,o.g,o.b)==0x008040ff);assert(valid(s));std::puts("Lighting, ground projection and color tests passed");}
