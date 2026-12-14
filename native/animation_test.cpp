#include "animation.h"
#include <cassert>
#include <limits>
#include <cstdio>
int main(){
 Scene s{};demo(s);Object o=s.obj[0],target=o;AnimClip clip;
 assert(!clip.sample(0,target)&&!clip.ready());
 assert(clip.capture(0,o)&&!clip.ready());
 o.x=9;o.sy=3;o.angle=350;assert(clip.capture(4,o)&&clip.ready());
 clip.pose[0].yaw=10;
 assert(clip.sample(60,target)&&ab(target.x-4)<.001f&&ab(target.sy-2)<.001f);
 assert(target.angle<.001f||target.angle>359.999f);
 assert(target.kind==s.obj[0].kind&&target.dynamic==s.obj[0].dynamic);
 assert(clip.sample(120,target)&&target.x==9&&target.angle==350);
 assert(clip.sample(500,target)&&target.x==9);
 o.x=std::numeric_limits<float>::quiet_NaN();assert(!clip.capture(1,o)&&!clip.has(1));
 assert(!clip.capture(5,target));
 clip.loop=false;clip.advance(100);clip.advance(100);assert(clip.frame==120);
 clip.loop=true;clip.advance(1);assert(clip.frame==0);
 AnimFile file{};AnimClip restored;assert(file.pack(clip)&&file.unpack(restored));
 assert(restored.mask==clip.mask&&restored.loop==clip.loop&&restored.frame==0);
 assert(restored.sample(60,target)&&ab(target.x-4)<.001f);
 auto corrupt=file;corrupt.version=2;assert(!corrupt.unpack(restored)&&restored.mask==clip.mask);
 corrupt=file;corrupt.mask=32;assert(!corrupt.unpack(restored));
 corrupt=file;corrupt.pose[0].sx=0;assert(!corrupt.unpack(restored));
 corrupt=file;corrupt.pose[0].yaw=std::numeric_limits<float>::quiet_NaN();assert(!corrupt.unpack(restored));
 corrupt=file;corrupt.pose[1].x=1;assert(!corrupt.unpack(restored));
 corrupt=file;corrupt.loop=2;assert(!corrupt.unpack(restored));
 clip.clear();assert(!clip.ready()&&!clip.sample(0,target));
 puts("Animation: sparse keyframes, pose validation, shortest yaw, loop and clamp passed");
}
