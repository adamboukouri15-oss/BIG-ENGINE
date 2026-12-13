#include "core.h"
#include "render_math.h"
#include <cassert>
#include <cmath>
#include <cstdio>
int main(){for(int i=-720;i<=720;i+=5)assert(std::abs(sn(i)-std::sin(i*3.141592653589793/180))<.00002);Camera c=makeCamera(1000,680,0,0,12,0,0);Screen p;assert(project(c,cameraPoint(c,{0,.8f,0}),p)&&p.x==500&&std::abs(p.y-340)<=1);Vec a={0,0,-1},b={1,1,2};assert(clipSegment(a,b)&&std::abs(a.z-.1f)<.00001&&project(c,a,p));Vec poly[4]={{0,0,-1},{1,0,2},{1,1,2},{0,1,2}},out[6];assert(clipPolygon(poly,4,out)==5);for(int i=0;i<5;i++)assert(project(c,out[i],p));Scene s={};demo(s);for(unsigned i=0;i<s.count;i++)assert(project(c,cameraPoint(c,objectPoint(s.obj[i],{0,0,0})),p));puts("5 renderer checks passed");}
