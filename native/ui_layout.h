#pragma once
struct Region{int x,y,w,h;};
inline bool contains(Region r,int x,int y){return x>=r.x&&y>=r.y&&x<r.x+r.w&&y<r.y+r.h;}
struct Layout{Region top,left,view,right,bottom;};
inline int clampInt(int x,int a,int b){if(b<a)b=a;return x<a?a:x>b?b:x;}
inline Layout layoutFor(int w,int h,int left=220,int right=260,int bottom=205){
 int t=h>=100?40:1,footer=h>=100?22:0;
 int l=clampInt(left,w<640?80:120,w/3),r=clampInt(right,w<640?100:160,w/3);
 if(l+r>=w){l=w/4;r=w/4;}
 int usable=h-t-footer,b=clampInt(bottom,usable<200?20:72,usable/2);
 if(b>=usable)b=usable>1?usable-1:0;
 int vh=usable-b;if(vh<1)vh=1;int vw=w-l-r;if(vw<1)vw=1;
 return {{0,0,w,t},{0,t,l,vh},{l,t,vw,vh},{l+vw,t,r,vh+b},{0,t+vh,l+vw,b+footer}};
}
inline float bounded(float v,float lo,float hi){return v<lo?lo:v>hi?hi:v;}
inline bool adjustObject(Object& o,unsigned field,int direction){if(field>6||!direction)return false;float* values[]={&o.x,&o.y,&o.z,&o.angle,&o.sx,&o.sy,&o.sz};float step=field==3?15.f:field>=4?.1f:.25f;float lo=field>=4?.1f:field==3?-36000.f:-1000.f,hi=field>=4?30.f:field==3?36000.f:1000.f;float old=*values[field];*values[field]=bounded(old+step*direction,lo,hi);return old!=*values[field];}
