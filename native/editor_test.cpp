#include "core.h"
#include "ui_layout.h"
#include "editor_tools.h"
#include <cassert>
#include <cstdio>
int main(){static History h;Scene s={};demo(s);float x=s.obj[0].x;h.record(s);s.obj[0].x=3;assert(h.back(s)&&s.obj[0].x==x);assert(h.forward(s)&&s.obj[0].x==3);h.back(s);h.record(s);assert(!h.forward(s));for(int i=0;i<30;i++){h.record(s);s.obj[0].x=float(i);}assert(h.nu==24);for(int i=0;i<24;i++)assert(h.back(s));assert(!h.back(s));Object a=s.obj[0],o=a;dragTransform(o,a,1,0,1.13f,true);assert(o.x==a.x+1.25f);dragTransform(o,a,1,1,9999,false);assert(o.y==1000);dragTransform(o,a,2,1,32,true);assert(o.angle==a.angle+30);dragTransform(o,a,3,2,-100,false);assert(o.sz==.1f);assert(duplicateObject(s)&&s.count==4&&valid(s));h.clear();assert(!h.back(s)&&!h.forward(s));std::puts("Advanced editor history and transform tests passed");}
