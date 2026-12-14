#include "gltf_rig.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <vector>
static novaGltf::Importer src;
static novaGltf::ImportedRig rig;
int main(){
 const char* j=R"({"asset":{"version":"2.0"},"buffers":[{"byteLength":64}],"bufferViews":[{"buffer":0,"byteLength":8},{"buffer":0,"byteOffset":8,"byteLength":24},{"buffer":0,"byteOffset":32,"byteLength":32}],"accessors":[{"bufferView":0,"componentType":5126,"count":2,"type":"SCALAR"},{"bufferView":1,"componentType":5126,"count":2,"type":"VEC3"},{"bufferView":2,"componentType":5126,"count":2,"type":"VEC4"}],"nodes":[{"children":[1]},{"translation":[0,1,0]}],"skins":[{"joints":[1,0]}],"animations":[{"samplers":[{"input":0,"output":1},{"input":0,"output":2}],"channels":[{"sampler":0,"target":{"node":0,"path":"translation"}},{"sampler":1,"target":{"node":0,"path":"rotation"}}]}]})";
 float f[]={0,2,0,0,0,2,0,0,0,0,0,1,0,0,1,0};
 std::vector<unsigned char>b;auto u=[&](unsigned v){for(unsigned k=0;k<4;k++)b.push_back((v>>(8*k))&255);};unsigned n=(unsigned(strlen(j))+3)&~3u;
 u(0x46546c67);u(2);u(28+n+64);u(n);u(0x4e4f534a);b.insert(b.end(),j,j+strlen(j));while(b.size()<20+n)b.push_back(' ');u(64);u(0x004e4942);auto*r=(unsigned char*)f;b.insert(b.end(),r,r+64);
 assert(src.prepare(b.data(),unsigned(b.size()))&&rig.parse(src));assert(rig.bones==2&&rig.tracks==2&&rig.duration==2);
 RigJoint out[32];assert(rig.evaluate(1,out,32)&&ab(out[1].point.x-1)<.001f&&ab(out[0].point.x)<.003f&&ab(out[0].point.y)<.003f);
 assert(rig.evaluate(2,out,32)&&ab(out[0].point.x-2)<.003f&&ab(out[0].point.y+1)<.003f);assert(!rig.evaluate(1,out,1));
 for(unsigned k=0;k<4;k++)b[28+n+4+k]=0;assert(src.prepare(b.data(),unsigned(b.size()))&&!rig.parse(src));assert(!src.prepare(b.data(),unsigned(b.size()-1)));
 puts("glTF rig: GLB, unordered joints, translation, quaternion interpolation and malformed input passed");
}
