#include "skeleton.h"
#include <cassert>
#include <cstdio>
#include <limits>
int main(){
 Skeleton s;RigJoint out[32];assert(!s.evaluate(out,32,{0,0,0},0));
 s.humanoid();assert(s.valid()&&s.count==15);
 assert(s.evaluate(out,32,{2,3,4},0));assert(ab(out[2].point.y-3.87f)<.001f);
 assert(ab(out[5].point.x-1.01f)<.001f);
 s.bone[3].rotation.z=90;assert(s.evaluate(out,32,{2,3,4},0));
 assert(ab(out[4].point.x-out[3].point.x)<.002f);
 assert(ab(out[4].point.y-(out[3].point.y-.38f))<.002f);
 s.rest();assert(s.evaluate(out,32,{2,3,4},90));assert(ab(out[5].point.z-4.99f)<.002f);
 assert(s.walk(15)&&s.evaluate(out,32,{0,1,0},0));assert(out[10].point.z<-.1f&&out[13].point.z>.1f);
 assert(!s.evaluate(out,14,{0,0,0},0));
 s.bone[4].parent=4;assert(!s.valid()&&!s.evaluate(out,32,{0,0,0},0));
 s.humanoid();s.bone[1].rotation.x=std::numeric_limits<float>::quiet_NaN();assert(!s.valid());
 s.humanoid();s.count=33;assert(!s.valid());
 puts("Skeleton: hierarchy, local rotations, root yaw, walk poses and invalid data passed");
}
