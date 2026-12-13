#pragma once
struct Light{Vec dir;float ambient,diffuse;Vec tint;};
inline Vec sub3(Vec a,Vec b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
inline float dot3(Vec a,Vec b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline Vec cross3(Vec a,Vec b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline Vec unit3(Vec a){float m=ab(a.x);if(ab(a.y)>m)m=ab(a.y);if(ab(a.z)>m)m=ab(a.z);if(m<.000001f)return {0,1,0};a={a.x/m,a.y/m,a.z/m};float v=dot3(a,a),r=1;for(int i=0;i<6;i++)r=.5f*(r+v/r);return {a.x/r,a.y/r,a.z/r};}
inline Light lightPreset(unsigned n){if(n==1)return {unit3({-.7f,1,.4f}),.34f,.76f,{1,.96f,.87f}};if(n==2)return {unit3({.8f,.65f,-.4f}),.22f,.66f,{1,.72f,.48f}};return {unit3({.45f,1,.7f}),.42f,.68f,{.93f,.97f,1}};}
inline Vec faceLight(const Object&o,const Vec* v,int n,Light l){Vec normal=unit3(cross3(sub3(v[1],v[0]),sub3(v[2],v[0]))),center={0,0,0};for(int i=0;i<n;i++){center.x+=v[i].x/n;center.y+=v[i].y/n;center.z+=v[i].z/n;}if(dot3(normal,sub3(center,{o.x,o.y,o.z}))<0)normal={-normal.x,-normal.y,-normal.z};float f=l.ambient+l.diffuse*clamp01(dot3(normal,l.dir));return {clamp01(o.r*f*l.tint.x),clamp01(o.g*f*l.tint.y),clamp01(o.b*f*l.tint.z)};}
inline Vec groundShadow(Vec p,Light l){float y=p.y>0?p.y:0;return {p.x-y*l.dir.x/l.dir.y,0,p.z-y*l.dir.z/l.dir.y};}
inline unsigned color24(float r,float g,float b){return unsigned(clamp01(r)*255+.5f)|(unsigned(clamp01(g)*255+.5f)<<8)|(unsigned(clamp01(b)*255+.5f)<<16);}
inline void applyColor(Object&o,unsigned c){o.r=float(c&255)/255;o.g=float((c>>8)&255)/255;o.b=float((c>>16)&255)/255;}
