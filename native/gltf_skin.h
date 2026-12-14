#pragma once
#include "gltf_rig.h"
namespace novaGltf {
// Bounded imported mesh preview. Raw glTF positions and inverse bind matrices,
// not the normalized static geometry importer. Joint indices are skin slots.
struct ImportedSkin {
 struct Vertex{Vec pos;unsigned joint[4];float weight[4];};
 unsigned vertices=0,triangles=0,bones=0;
 Vertex vertex[MaxVertices];
 Triangle face[MaxTriangles];
 float inverse[ImportedRig::maxBones][16];
 static bool access(const Importer&s,unsigned id,const char* type,unsigned components,unsigned maxCount,Access&out,bool normalized=false){
  auto&j=s.j;int a=j.item(j.field(0,"accessors"),id);unsigned view,off,n,component;
  if(a<0||!j.absent(a,"sparse")||!j.absent(a,"extensions")||!j.eq(j.field(a,"type"),type)||
     !j.uintField(a,"bufferView",view)||!j.uintField(a,"byteOffset",off,0)||!j.uintField(a,"count",n)||!n||n>maxCount||!j.uintField(a,"componentType",component))return false;
  unsigned unit=component==5121?1:component==5123?2:component==5125||component==5126?4:0;
  int norm=j.field(a,"normalized");if(norm!=-1&&(norm<0||j.t[norm].kind!=(normalized?'t':'f')))return false;
  if(normalized&&norm==-1)return false;
  if(!unit)return false;unsigned elem=unit*components;
  int v=j.item(j.field(0,"bufferViews"),view);unsigned buffer,base,len,stride;
  if(v<0||!j.absent(v,"extensions")||!j.uintField(v,"buffer",buffer)||buffer||!j.uintField(v,"byteOffset",base,0)||!j.uintField(v,"byteLength",len)||!j.uintField(v,"byteStride",stride,elem))return false;
  if(base>s.size||len>s.size-base||off>len||elem>len-off||stride<elem||stride>252||stride%unit||base%unit||off%unit||n-1>(len-off-elem)/stride)return false;
  out={s.bin+base+off,n,stride,component};return true;
 }
 static bool identityNode(const Json&j,int node){
  if(!j.absent(node,"matrix"))return false;
  float a[4];
  if(!j.absent(node,"translation")&&(!ImportedRig::vector(j,j.field(node,"translation"),a,3)||a[0]!=0||a[1]!=0||a[2]!=0))return false;
  if(!j.absent(node,"rotation")&&(!ImportedRig::vector(j,j.field(node,"rotation"),a,4)||a[0]!=0||a[1]!=0||a[2]!=0||ab(a[3])!=1))return false;
  if(!j.absent(node,"scale")&&(!ImportedRig::vector(j,j.field(node,"scale"),a,3)||a[0]!=1||a[1]!=1||a[2]!=1))return false;
  return true;
 }
 // Return false for malformed or unsupported skin; caller may accept bone-only
 // files with no meshes, but must not silently accept an invalid weighted mesh.
 bool parse(const Importer&s,const ImportedRig&rig){
  vertices=triangles=bones=0;auto&j=s.j;
  if(!rig.bones||rig.bones>ImportedRig::maxBones)return false;
  int meshes=j.field(0,"meshes"),mesh=j.item(meshes,0),nodes=j.field(0,"nodes");
  if(mesh<0||j.item(meshes,1)>=0)return false;
  int meshNode=-1;
  for(unsigned i=0;i<ImportedRig::maxNodes;i++){
   int node=j.item(nodes,i);if(node<0)break;
   if(!j.absent(node,"mesh")){
    unsigned id,skin;if(meshNode>=0||!j.uintField(node,"mesh",id)||id||!j.uintField(node,"skin",skin)||skin||!identityNode(j,node)||rig.joint(i)>=0)return false;
    meshNode=int(i);
   }
  }
  if(meshNode<0)return false;
  for(unsigned i=0;i<ImportedRig::maxNodes;i++){
   int node=j.item(nodes,i);if(node<0)break;
   int children=j.field(node,"children");
   for(unsigned k=0;k<ImportedRig::maxNodes;k++){int ch=j.item(children,k);if(ch<0)break;unsigned id;if(!j.uintAt(ch,id)||id==unsigned(meshNode))return false;}
  }
  int primitives=j.field(mesh,"primitives"),p=j.item(primitives,0),attrs=j.field(p,"attributes");
  if(p<0||j.item(primitives,1)>=0||!j.absent(p,"extensions")||!j.absent(p,"targets")||!j.absent(attrs,"JOINTS_1")||!j.absent(attrs,"WEIGHTS_1"))return false;
  unsigned mode,pi,ji,wi;
  if(!j.uintField(p,"mode",mode,4)||mode!=4||!j.uintField(attrs,"POSITION",pi)||!j.uintField(attrs,"JOINTS_0",ji)||!j.uintField(attrs,"WEIGHTS_0",wi))return false;
  Access positions{},joints{},weights{};
  if(!access(s,pi,"VEC3",3,MaxVertices,positions)||positions.component!=5126||
     !access(s,ji,"VEC4",4,MaxVertices,joints)||(joints.component!=5121&&joints.component!=5123))return false;
  // Float or normalized unsigned integer weights.
  if(!access(s,wi,"VEC4",4,MaxVertices,weights,false)||weights.component!=5126){
   if(!access(s,wi,"VEC4",4,MaxVertices,weights,true)||(weights.component!=5121&&weights.component!=5123))return false;
  }
  if(positions.count!=joints.count||positions.count!=weights.count)return false;
  for(unsigned i=0;i<positions.count;i++){
   auto*a=positions.p+i*positions.stride;auto*b=joints.p+i*joints.stride;auto*c=weights.p+i*weights.stride;
   auto&v=vertex[i];v.pos={readFloat(a),readFloat(a+4),readFloat(a+8)};
   if(!Skeleton::boundedVec(v.pos,100))return false;
   unsigned js=joints.component==5121?1:2,ws=weights.component==5121?1:weights.component==5123?2:4;float sum=0;
   for(unsigned k=0;k<4;k++){
    v.joint[k]=readLE(b+k*js,js);if(v.joint[k]>=rig.bones)return false;
    float weight=weights.component==5126?readFloat(c+k*ws):float(readLE(c+k*ws,ws))/(ws==1?255.f:65535.f);
    if(!(weight>=0&&weight<=1))return false;v.weight[k]=weight;sum+=weight;
   }
   if(!(sum>.98f&&sum<1.02f))return false;
   for(float&w:v.weight)w/=sum;
  }
  unsigned n=positions.count;int idx=j.field(p,"indices");Access indices{};
  if(idx!=-1){unsigned id;if(!j.uintAt(idx,id)||!sAccess(s,id,indices))return false;n=indices.count;}
  if(!n||n%3||n/3>MaxTriangles)return false;
  for(unsigned i=0;i<n;i+=3){
   unsigned a[3];
   for(unsigned k=0;k<3;k++){unsigned bytes=indices.component==5121?1:indices.component==5123?2:4;a[k]=idx==-1?i+k:readLE(indices.p+(i+k)*indices.stride,bytes);if(a[k]>=positions.count)return false;}
   if(a[0]==a[1]||a[0]==a[2]||a[1]==a[2])return false;
   face[i/3]={{(unsigned short)a[0],(unsigned short)a[1],(unsigned short)a[2]}};
  }
  int skin=j.item(j.field(0,"skins"),0),mat=j.field(skin,"inverseBindMatrices");
  if(mat==-1){for(unsigned i=0;i<rig.bones;i++)for(unsigned k=0;k<16;k++)inverse[i][k]=k%5==0?1.f:0.f;}
  else{
   unsigned id;Access a{};if(!j.uintAt(mat,id)||!access(s,id,"MAT4",16,ImportedRig::maxBones,a)||a.component!=5126||a.count!=rig.bones)return false;
   for(unsigned i=0;i<rig.bones;i++){
    for(unsigned k=0;k<16;k++){float v=readFloat(a.p+i*a.stride+k*4);if(!finiteRange(v,1000))return false;inverse[i][k]=v;}
    auto*m=inverse[i];if(m[3]!=0||m[7]!=0||m[11]!=0||m[15]!=1)return false;
   }
  }
  vertices=positions.count;triangles=n/3;bones=rig.bones;return true;
 }
 static bool sAccess(const Importer&s,unsigned id,Access&out){
  if(!access(s,id,"SCALAR",1,MaxTriangles*3,out)||out.component==5126)return false;
  return out.stride==(out.component==5121?1:out.component==5123?2:4);
 }
 bool deform(const RigJoint*pose,unsigned count,Vec*out,unsigned cap)const{
  if(!pose||!out||!vertices||vertices>MaxVertices||!triangles||triangles>MaxTriangles||!bones||bones>ImportedRig::maxBones||count!=bones||cap<vertices)return false;
  for(unsigned i=0;i<vertices;i++){
   const auto&v=vertex[i];Vec p{};
   for(unsigned k=0;k<4;k++){
    unsigned joint=v.joint[k];float w=v.weight[k];if(joint>=bones||!(w>=0&&w<=1))return false;if(!w)continue;
    const float*m=inverse[joint];Vec q={m[0]*v.pos.x+m[4]*v.pos.y+m[8]*v.pos.z+m[12],m[1]*v.pos.x+m[5]*v.pos.y+m[9]*v.pos.z+m[13],m[2]*v.pos.x+m[6]*v.pos.y+m[10]*v.pos.z+m[14]};
    q=rigAdd(pose[joint].point,rigTransform(pose[joint].basis,q));p=rigAdd(p,{q.x*w,q.y*w,q.z*w});
   }
   if(!Skeleton::boundedVec(p,1000000))return false;out[i]=p;
  }
  return true;
 }
};
}
