#include "gltf_skin.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <vector>
static novaGltf::Importer src;
static novaGltf::ImportedRig rig;
static novaGltf::ImportedSkin skin;
static novaGltf::ImportedClips clips;
static Vec points[MaxVertices];
int main(){
 const char* json=R"({"asset":{"version":"2.0"},"buffers":[{"byteLength":294}],"bufferViews":[{"buffer":0,"byteLength":8},{"buffer":0,"byteOffset":8,"byteLength":24},{"buffer":0,"byteOffset":32,"byteLength":32},{"buffer":0,"byteOffset":64,"byteLength":36},{"buffer":0,"byteOffset":100,"byteLength":12},{"buffer":0,"byteOffset":112,"byteLength":48},{"buffer":0,"byteOffset":160,"byteLength":128},{"buffer":0,"byteOffset":288,"byteLength":6}],"accessors":[{"bufferView":0,"componentType":5126,"count":2,"type":"SCALAR"},{"bufferView":1,"componentType":5126,"count":2,"type":"VEC3"},{"bufferView":2,"componentType":5126,"count":2,"type":"VEC4"},{"bufferView":3,"componentType":5126,"count":3,"type":"VEC3"},{"bufferView":4,"componentType":5121,"count":3,"type":"VEC4"},{"bufferView":5,"componentType":5126,"count":3,"type":"VEC4"},{"bufferView":6,"componentType":5126,"count":2,"type":"MAT4"},{"bufferView":7,"componentType":5123,"count":3,"type":"SCALAR"}],"nodes":[{"children":[1]},{"translation":[0,1,0]},{"mesh":0,"skin":0}],"skins":[{"joints":[1,0],"inverseBindMatrices":6}],"meshes":[{"primitives":[{"attributes":{"POSITION":3,"JOINTS_0":4,"WEIGHTS_0":5},"indices":7}]}],"animations":[{"samplers":[{"input":0,"output":1},{"input":0,"output":2}],"channels":[{"sampler":0,"target":{"node":0,"path":"translation"}},{"sampler":1,"target":{"node":0,"path":"rotation"}}]},{"samplers":[{"input":0,"output":2}],"channels":[{"sampler":0,"target":{"node":0,"path":"rotation"}}]}]})";
 unsigned char bin[296]={};
 float motion[]={0,2,0,0,0,2,0,0,0,0,0,1,0,0,1,0},pos[]={0,0,0,0,1,0,1,0,0},weight[]={1,0,0,0,1,0,0,0,.5f,.5f,0,0};
 unsigned char joint[]={1,0,0,0,0,1,0,0,0,1,0,0};
 float matrix[]={1,0,0,0,0,1,0,0,0,0,1,0,0,-1,0,1,1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
 unsigned short index[]={0,1,2};
 memcpy(bin,motion,64);memcpy(bin+64,pos,36);memcpy(bin+100,joint,12);memcpy(bin+112,weight,48);memcpy(bin+160,matrix,128);memcpy(bin+288,index,6);
 std::vector<unsigned char>b;auto u=[&](unsigned v){for(unsigned k=0;k<4;k++)b.push_back((v>>(k*8))&255);};
 unsigned len=(unsigned(strlen(json))+3)&~3u;u(0x46546c67);u(2);u(28+len+296);u(len);u(0x4e4f534a);
 b.insert(b.end(),json,json+strlen(json));while(b.size()<20+len)b.push_back(' ');u(296);u(0x004e4942);b.insert(b.end(),bin,bin+296);
 assert(src.prepare(b.data(),unsigned(b.size()))&&rig.parse(src)&&skin.parse(src,rig));
 assert(skin.vertices==3&&skin.triangles==1&&skin.bones==2);
 RigJoint pose[32];assert(rig.evaluate(0,pose,32)&&skin.deform(pose,2,points,MaxVertices));
 assert(ab(points[0].x)<.001f&&ab(points[1].y-1)<.001f&&ab(points[2].x-1)<.001f);
 pose[0].point.x+=2;assert(skin.deform(pose,2,points,MaxVertices));
 assert(ab(points[0].x)<.001f&&ab(points[1].x-2)<.001f&&ab(points[2].x-2)<.001f);
 assert(rig.evaluate(1,pose,32)&&skin.deform(pose,2,points,MaxVertices));
 assert(ab(points[0].x-1)<.003f&&ab(points[1].x)<.003f&&ab(points[1].y)<.003f&&ab(points[2].x-1)<.003f&&ab(points[2].y-1)<.003f);
 assert(!skin.deform(pose,2,points,2));
 assert(clips.parse(src)&&clips.count==2&&clips.active==0);
 assert(clips.advance(1)&&clips.evaluate(pose,32)&&ab(pose[1].point.x-1)<.003f);
 assert(clips.select(1,true)&&clips.blending()&&clips.evaluate(pose,32)&&ab(pose[1].point.x-1)<.003f);
 assert(!clips.select(0,true));
 assert(clips.advance(.125f)&&clips.evaluate(pose,32)&&ab(pose[1].point.x-.5625f)<.003f);
 assert(skin.deform(pose,2,points,MaxVertices));
 assert(clips.advance(.125f)&&!clips.blending()&&clips.evaluate(pose,32)&&ab(pose[1].point.x)<.003f);
 assert(!clips.select(2,true)&&!clips.advance(-1));
 clips.reset();assert(clips.active==1&&clips.time==0);
 assert(clips.select(0,false)&&clips.advance(1)&&clips.advance(1)&&clips.advance(.25f));
 assert(ab(clips.time-.25f)<.003f);
 unsigned start=28+len;
 b[start+100]=2;assert(src.prepare(b.data(),unsigned(b.size()))&&!skin.parse(src,rig));b[start+100]=1;
 for(unsigned i=0;i<4;i++)b[start+112+i]=0;assert(src.prepare(b.data(),unsigned(b.size()))&&!skin.parse(src,rig));
 memcpy(b.data()+start+112,weight,48);b[start+292]=3;assert(src.prepare(b.data(),unsigned(b.size()))&&!skin.parse(src,rig));
 puts("Imported skin: GLB bind matrices, mixed influences, animated vertices and malformed data passed");
}
