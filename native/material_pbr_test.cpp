#include "material_pbr.h"
#include <cassert>
#include <cstdio>
int main(){
 for(unsigned i=0;i<5;i++){auto p=materialPreset(i);assert(p.metallic>=0&&p.metallic<=1&&p.roughness>=.04f&&p.roughness<=1);}
 assert(!materialPreset(0).pbr&&materialPreset(2).metallic==1&&materialPreset(3).textured==1);
 assert(materialTexel(0,0)!=materialTexel(8,0)&&materialTexel(0,0)==materialTexel(8,8));
 for(int yaw=0;yaw<360;yaw+=30)for(int pitch=5;pitch<80;pitch+=10){
  auto c=makeCamera(800,600,yaw,pitch,12,2,-4);
  Vec v={3,1,-2},r=inverseCamera(c,cameraPoint(c,v));
  assert(ab(r.x-v.x)<.002f&&ab(r.y-v.y)<.002f&&ab(r.z-v.z)<.002f);
 }
 puts("Material presets, texture pattern and inverse camera passed");
}
