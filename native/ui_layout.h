#pragma once
struct Region{int x,y,w,h;};
inline bool contains(Region r,int x,int y){return x>=r.x&&y>=r.y&&x<r.x+r.w&&y<r.y+r.h;}
struct Layout{Region top,left,view,right,bottom;};
inline bool wideEditor(int w,int h){return w>=1000&&h>=680;}
// One geometry source for toolbar paint and input hit regions.
struct Toolbar {Region file[5],play[3],update,district,quest;bool stacked;};
inline int clampInt(int x,int a,int b){if(b<a)b=a;return x<a?a:x>b?b:x;}
inline Layout layoutFor(int w,int h,int left=240,int right=266,int bottom=228){
 bool wide=wideEditor(w,h);
 int t=h>=100?(wide?88:40):1,footer=h>=100?22:0;
 int l=clampInt(left,w<640?80:120,w/3),r=clampInt(right,w<640?100:160,w/3);
 if(l+r>=w){l=w/4;r=w/4;}
 int usable=h-t-footer,b=clampInt(bottom,usable<200?20:72,usable/2);
 if(b>=usable)b=usable>1?usable-1:0;
 int vh=usable-b;if(vh<1)vh=1;int vw=w-l-r;if(vw<1)vw=1;
 return {{0,0,w,t},{0,t,l,vh},{l,t,vw,vh},{l+vw,t,r,wide?vh:vh+b},{0,t+vh,wide?w:l+vw,b+footer}};
}
inline Toolbar toolbarFor(int w,int h){
 Toolbar a={};a.stacked=wideEditor(w,h);
 int y=a.stacked?45:6,bh=a.stacked?32:28;
 int x=a.stacked?14:(w>=850?142:8);
 int widths[5]={58,64,64,66,66};
 for(int i=0;i<5;i++){int bw=a.stacked?widths[i]:w>=850?48:w>=540?44:clampInt((w-22)/9,22,44);a.file[i]={x,y,bw,bh};x+=bw+6;}
 int pw=a.stacked?82:w>=540?54:clampInt((w-22)/9,22,44);
 int pause=a.stacked?74:pw+8,stop=a.stacked?67:pw;
 int center=w/2-(pw+pause+stop+12)/2;
 if(center<x+8)center=x+8;
 a.play[0]={center,y,pw,bh};a.play[1]={center+pw+6,y,pause,bh};a.play[2]={center+pw+pause+12,y,stop,bh};
 int edge=a.play[2].x+stop+8,rr=w-14;
 if(rr-edge>=116){int uw=a.stacked?146:116;if(rr-edge<uw)uw=116;a.update={rr-uw,y,uw,bh};rr-=uw+8;}
 if(rr-edge>=98){a.quest={rr-98,y,98,bh};rr-=106;}
 if(rr-edge>=76)a.district={rr-76,y,76,bh};
 return a;
}
inline float bounded(float v,float lo,float hi){return v<lo?lo:v>hi?hi:v;}
inline bool adjustObject(Object& o,unsigned field,int direction){if(field>6||!direction)return false;float* values[]={&o.x,&o.y,&o.z,&o.angle,&o.sx,&o.sy,&o.sz};float step=field==3?15.f:field>=4?.1f:.25f;float lo=field>=4?.1f:field==3?-36000.f:-1000.f,hi=field>=4?30.f:field==3?36000.f:1000.f;float old=*values[field];*values[field]=bounded(old+step*direction,lo,hi);return old!=*values[field];}
