#include "motion_controller.h"
#include <cassert>
#include <cstdio>
int main(){
 Skeleton rig;rig.humanoid();MotionController c;
 assert(c.reset(rig,Motion::idle));assert(c.advance(rig,6));
 Vec before=rig.bone[3].rotation;
 assert(c.request(rig,Motion::walk)&&c.elapsed==0);
 assert(rig.bone[3].rotation.z==before.z);
 assert(c.advance(rig,1)&&c.elapsed==1);
 assert(ab(rig.bone[3].rotation.z-before.z)<1);
 Vec mid=rig.bone[3].rotation;
 assert(c.request(rig,Motion::run)&&c.elapsed==0);
 assert(rig.bone[3].rotation.z==mid.z);
 assert(c.advance(rig,6)&&c.advance(rig,6)&&c.elapsed==12);
 Skeleton expected;expected.humanoid();assert(c.sample(expected,Motion::run,c.phase));
 for(unsigned i=0;i<15;i++)assert(ab(rig.bone[i].rotation.x-expected.bone[i].rotation.x)<.001f);
 assert(c.request(rig,Motion::run)&&c.elapsed==12);
 assert(!c.request(rig,static_cast<Motion>(3))&&!c.advance(rig,7));
 assert(c.request(rig,Motion::idle)&&c.advance(rig,6)&&c.advance(rig,6));
 assert(rig.valid()&&c.state==Motion::idle);
 puts("Motion controller: idle/walk/run, smooth transitions, interruption and bounds passed");
}
