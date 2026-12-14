#include "core.h"
#include "ui_layout.h"
#include "nova_theme.h"
#include <initializer_list>
#include <cassert>
#include <cstdio>
int main(){for(auto w:{640,800,1024,1366,1920}){for(auto h:{400,600,768,1080}){auto a=layoutFor(w,h);assert(a.top.w==w);assert(a.left.x+a.left.w==a.view.x);assert(a.view.x+a.view.w==a.right.x);assert(a.right.x+a.right.w==w);assert(a.view.w>0&&a.view.h>0);assert(a.bottom.y+a.bottom.h==h);assert(contains(a.view,a.view.x,a.view.y));assert(!contains(a.view,a.right.x,a.right.y));}}for(int w:{640,800,850,1000,1280,1440,1920})for(int h:{400,600,680,900,1080}){
 auto a=layoutFor(w,h);auto t=toolbarFor(w,h);
 assert(a.bottom.w==a.right.x);
 assert(a.right.y+a.right.h==h-24);
 auto focus=layoutFor(w,h,216,270,208,true);assert(focus.view.w==w&&focus.view.h==h-focus.top.h-24&&focus.left.w==0&&focus.right.w==0&&focus.bottom.w==0);
 auto tabs=workspaceTabsFor(w,h);for(int k=0;k<4;k++)if(tabs.tab[k].w){auto q=tabs.tab[k];assert(q.x>=310&&q.x+q.w<=w&&q.y+q.h<=37);if(k)assert(tabs.tab[k-1].x+tabs.tab[k-1].w<=q.x);}
 Region all[]={t.file[0],t.file[1],t.file[2],t.file[3],t.file[4],t.play[0],t.play[1],t.play[2],t.update,t.district,t.quest};
 for(int i=0;i<11;i++){auto r=all[i];if(!r.w)continue;assert(r.x>=0&&r.x+r.w<=w&&r.y+r.h<=a.top.h);for(int j=0;j<i;j++){auto q=all[j];if(q.w)assert(r.x+r.w<=q.x||q.x+q.w<=r.x||r.y+r.h<=q.y||q.y+q.h<=r.y);}}
 }
 static_assert(novaTheme::primary==0xCB6717&&novaTheme::bg==0x181310);
 Scene s={};demo(s);Object &o=s.obj[0];assert(adjustObject(o,0,1)&&o.x==-.75f);assert(adjustObject(o,3,1)&&o.angle==15);assert(adjustObject(o,4,-1)&&o.sx>.89f&&o.sx<.91f);for(int i=0;i<1000;i++)adjustObject(o,4,-1);assert(o.sx==.1f&&valid(s));for(int i=0;i<1000;i++)adjustObject(o,4,1);assert(o.sx==30&&valid(s));assert(!adjustObject(o,7,1));puts("Layout: 20 window sizes; transform bounds and hit testing passed");}
