#include "core.h"
#include "ui_layout.h"
#include <initializer_list>
#include <cassert>
#include <cstdio>
int main(){for(auto w:{640,800,1024,1366,1920}){for(auto h:{400,600,768,1080}){auto a=layoutFor(w,h);assert(a.top.w==w);assert(a.left.x+a.left.w==a.view.x);assert(a.view.x+a.view.w==a.right.x);assert(a.right.x+a.right.w==w);assert(a.view.w>0&&a.view.h>0);assert(a.bottom.y+a.bottom.h==h);assert(contains(a.view,a.view.x,a.view.y));assert(!contains(a.view,a.right.x,a.right.y));}}Scene s={};demo(s);Object &o=s.obj[0];assert(adjustObject(o,0,1)&&o.x==-.75f);assert(adjustObject(o,3,1)&&o.angle==15);assert(adjustObject(o,4,-1)&&o.sx>.89f&&o.sx<.91f);for(int i=0;i<1000;i++)adjustObject(o,4,-1);assert(o.sx==.1f&&valid(s));for(int i=0;i<1000;i++)adjustObject(o,4,1);assert(o.sx==30&&valid(s));assert(!adjustObject(o,7,1));puts("Layout: 20 window sizes; transform bounds and hit testing passed");}
