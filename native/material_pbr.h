#pragma once
#include "render_math.h"
struct MaterialPreset {float metallic, roughness, textured, pbr;};
inline MaterialPreset materialPreset(unsigned mode){
 switch(mode){
 case 1:return {0,.75f,0,1};
 case 2:return {1,.25f,0,1};
 case 3:return {0,.55f,1,1};
 case 4:return {.85f,.8f,1,1};
 default:return {0,1,0,0};
 }
}
inline Vec inverseCamera(const Camera& c,Vec p){
 float b=c.cp*(c.zoom-p.z)-c.sp*(p.y+.3f);
 float y=c.cp*(p.y+.3f)+c.sp*(c.zoom-p.z);
 return {c.cy*p.x-c.sy*b+c.panx,y+.5f,c.sy*p.x+c.cy*b+c.panz};
}
inline unsigned materialTexel(unsigned x,unsigned y){
 // Small original built-in neutral checker texture; no external assets.
 unsigned v=((x/8+y/8)&1)?176:245;
 return 0xff000000u|(v<<16)|(v<<8)|v;
}
