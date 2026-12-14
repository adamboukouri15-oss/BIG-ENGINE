#include "skinning.h"
#include <cassert>
#include <cstdio>
#include <limits>
static DemoSkin mesh;
static Vec out[DemoSkin::maxVertices];
int main(){
 Skeleton rig;rig.humanoid();assert(mesh.generate(rig));assert(mesh.vertices==168&&mesh.faces==280);
 RigJoint pose[32];assert(rig.evaluate(pose,32,{0,0,0},0)&&mesh.deform(pose,15,out,256));
 for(unsigned i=0;i<mesh.vertices;i++){
  Vec d=skinSub(out[i],mesh.vertex[i].bind);assert(skinDot(d,d)<.00001f);
 }
 assert(rig.evaluate(pose,32,{2,3,4},0)&&mesh.deform(pose,15,out,256));
 for(unsigned i=0;i<mesh.vertices;i++){
  Vec d=skinSub(out[i],rigAdd(mesh.vertex[i].bind,{2,3,4}));assert(skinDot(d,d)<.00001f);
 }
 assert(rig.walk(15)&&rig.evaluate(pose,32,{0,0,0},0)&&mesh.deform(pose,15,out,256));
 unsigned moved=0;for(unsigned i=0;i<mesh.vertices;i++){Vec d=skinSub(out[i],mesh.vertex[i].bind);if(skinDot(d,d)>.001f)++moved;}
 assert(moved>30);
 assert(!mesh.deform(pose,14,out,256)&&!mesh.deform(pose,15,out,1));
 mesh.vertex[0].weightA=std::numeric_limits<float>::quiet_NaN();assert(!mesh.deform(pose,15,out,256));
 mesh.vertex[0].weightA=1;mesh.vertex[0].a=15;assert(!mesh.deform(pose,15,out,256));
 mesh.vertex[0].a=0;mesh.face[0].index[0]=256;assert(!mesh.deform(pose,15,out,256));
 puts("Skinning: bind identity, root translation, animated deformation and malformed weights passed");
}
