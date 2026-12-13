#pragma once
#include "core.h"
struct Vec{float x,y,z;};struct Screen{long x,y;};struct Camera{float sy,cy,sp,cp,zoom,panx,panz,halfW,halfH,focal;};
inline float clamp01(float x){return x<0?0:x>1?1:x;}
inline float sinApprox(float a){while(a>3.14159265f)a-=6.2831853f;while(a< -3.14159265f)a+=6.2831853f;if(a>1.5707963f)a=3.14159265f-a;if(a< -1.5707963f)a=-3.14159265f-a;float x=a*a;return a*(1+x*(-1.f/6+x*(1.f/120+x*(-1.f/5040+x/362880))));}
inline float sn(float deg){return sinApprox(deg*.01745329252f);}inline float cs(float deg){return sn(deg+90);}
inline Camera makeCamera(int w,int h,float yaw,float pitch,float zoom,float px,float pz){return {sn(yaw),cs(yaw),sn(pitch),cs(pitch),zoom,px,pz,w*.5f,h*.5f,h*.833333f};}
inline Vec objectPoint(const Object&o,Vec p){float a=sn(o.angle),b=cs(o.angle);p.x*=o.sx;p.y*=o.sy;p.z*=o.sz;return {o.x+b*p.x+a*p.z,o.y+p.y,o.z-a*p.x+b*p.z};}
inline Vec cameraPoint(const Camera& c,Vec p){float x=p.x-c.panx,y=p.y-.5f,z=p.z-c.panz;float a=c.cy*x+c.sy*z,b=-c.sy*x+c.cy*z;return {a,c.cp*y-c.sp*b-.3f,c.zoom-(c.sp*y+c.cp*b)};}
inline bool project(const Camera&c,Vec p,Screen&out){if(p.z<.0999f)return false;float x=c.halfW+c.focal*p.x/p.z,y=c.halfH-c.focal*p.y/p.z;out.x=(long)(x<-30000?-30000:x>30000?30000:x);out.y=(long)(y<-30000?-30000:y>30000?30000:y);return true;}
inline Vec nearCross(Vec a,Vec b){float t=(.1f-a.z)/(b.z-a.z);return {a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t,.1f};}
inline bool clipSegment(Vec&a,Vec&b){if(a.z<.1f&&b.z<.1f)return false;if(a.z<.1f)a=nearCross(a,b);else if(b.z<.1f)b=nearCross(b,a);return true;}
inline int clipPolygon(const Vec*p,int n,Vec*out){int m=0;for(int i=0;i<n;i++){Vec a=p[(i+n-1)%n],b=p[i];bool ia=a.z>=.1f,ib=b.z>=.1f;if(ia!=ib)out[m++]=nearCross(a,b);if(ib)out[m++]=b;}return m;}

// The half sum of edge lengths bounds the radius at any rotation.
// Expand for trig approximation error and preserve a one-pixel border.
inline bool outsideView(const Camera& c, const Object& object) {
  Vec p = cameraPoint(c, {object.x, object.y, object.z});
  float r = .501f * (object.sx + object.sy + object.sz) + .001f;
  float farZ = p.z + r;
  return farZ < .0999f ||
         (ab(p.x) - r) * c.focal > (c.halfW + 1) * farZ ||
         (ab(p.y) - r) * c.focal > (c.halfH + 1) * farZ;
}
