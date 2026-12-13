#pragma once
struct Region{int x,y,w,h;};
inline bool contains(Region r,int x,int y){return x>=r.x&&y>=r.y&&x<r.x+r.w&&y<r.y+r.h;}
struct Layout{Region top,left,view,right,bottom;};
inline Layout layoutFor(int w,int h){int l=w<820?142:192,r=w<820?185:238,b=h<500?46:82,t=48;if(w<560){l=100;r=140;}if(h<340)b=28;int vh=h-t-b;if(vh<1)vh=1;int vw=w-l-r;if(vw<1)vw=1;return {{0,0,w,t},{0,t,l,vh},{l,t,vw,vh},{l+vw,t,r,vh},{0,t+vh,w,b}};}
inline float bounded(float v,float lo,float hi){return v<lo?lo:v>hi?hi:v;}
inline bool adjustObject(Object& o,unsigned field,int direction){if(field>6||!direction)return false;float* values[]={&o.x,&o.y,&o.z,&o.angle,&o.sx,&o.sy,&o.sz};float step=field==3?15.f:field>=4?.1f:.25f;float lo=field>=4?.1f:field==3?-36000.f:-1000.f,hi=field>=4?30.f:field==3?36000.f:1000.f;float old=*values[field];*values[field]=bounded(old+step*direction,lo,hi);return old!=*values[field];}
