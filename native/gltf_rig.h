#pragma once
#include "import_gltf_geometry.h"
#include "skeleton.h"
namespace novaGltf {
struct Quat {float x,y,z,w;};
inline float dotQ(Quat a,Quat b){return a.x*b.x+a.y*b.y+a.z*b.z+a.w*b.w;}
inline bool unitQ(Quat&q){float n=dotQ(q,q);if(!(n>.8f&&n<1.2f))return false;float k=1;for(int i=0;i<5;i++)k*=1.5f-.5f*n*k*k;q={q.x*k,q.y*k,q.z*k,q.w*k};return true;}
inline RigBasis basisQ(Quat q){float x=q.x,y=q.y,z=q.z,w=q.w;return {{1-2*(y*y+z*z),2*(x*y+z*w),2*(x*z-y*w)},{2*(x*y-z*w),1-2*(x*x+z*z),2*(y*z+x*w)},{2*(x*z+y*w),2*(y*z-x*w),1-2*(x*x+y*y)}};}
inline Quat blendQ(Quat a,Quat b,float t){
 float d=dotQ(a,b);if(d<0){b={-b.x,-b.y,-b.z,-b.w};d=-d;}float u=1-t,v=t;
 if(d<.9995f){float lo=0,hi=90;for(int i=0;i<16;i++){float m=(lo+hi)*.5f;if(cs(m)>d)lo=m;else hi=m;}float ang=(lo+hi)*.5f,den=sn(ang);if(den>.0001f){u=sn((1-t)*ang)/den;v=sn(t*ang)/den;}}
 Quat q={a.x*u+b.x*v,a.y*u+b.y*v,a.z*u+b.z*v,a.w*u+b.w*v};unitQ(q);return q;
}
struct ImportedRig {
 static constexpr unsigned maxNodes=128,maxBones=32,maxTracks=64,maxKeys=64;
 struct Bone{unsigned node;int parent;Vec pos;Quat rot;};
 struct Track{unsigned bone,count;bool rot,step;float time[maxKeys];Quat val[maxKeys];};
 unsigned bones=0,tracks=0;float duration=0;Bone bone[maxBones];Track track[maxTracks];
 int joint(unsigned n)const{for(unsigned i=0;i<bones;i++)if(bone[i].node==n)return int(i);return -1;}
 static bool vector(const Json&j,int a,float*v,unsigned n){
  if(a<0||j.t[a].kind!='['||j.item(a,n)>=0)return false;
  for(unsigned i=0;i<n;i++){int id=j.item(a,i);if(id<0)return false;Token t{(const char*)j.s+j.t[id].begin,(const char*)j.s+j.t[id].end};if(!t.number(v[i])||t.p!=t.end)return false;}return true;
 }
 static bool floats(const Importer&s,unsigned id,unsigned c,Access&out){
  auto&j=s.j;int a=j.item(j.field(0,"accessors"),id);unsigned view,off,n,type;
  if(a<0||!j.absent(a,"sparse")||!j.absent(a,"extensions")||!j.absent(a,"normalized")||
     !j.uintField(a,"bufferView",view)||!j.uintField(a,"byteOffset",off,0)||!j.uintField(a,"count",n)||!n||n>maxKeys||!j.uintField(a,"componentType",type)||type!=5126||!j.eq(j.field(a,"type"),c==1?"SCALAR":c==3?"VEC3":"VEC4"))return false;
  int v=j.item(j.field(0,"bufferViews"),view);unsigned buffer,base,len,stride,elem=c*4;
  if(v<0||!j.absent(v,"extensions")||!j.uintField(v,"buffer",buffer)||buffer||!j.uintField(v,"byteOffset",base,0)||!j.uintField(v,"byteLength",len)||!j.uintField(v,"byteStride",stride,elem))return false;
  if(base>s.size||len>s.size-base||off>len||elem>len-off||stride<elem||stride>252||stride%4||base%4||off%4||n-1>(len-off-elem)/stride)return false;
  out={s.bin+base+off,n,stride,5126};return true;
 }
 bool parse(const Importer&s,unsigned animationIndex=0){
  bones=tracks=0;duration=0;auto&j=s.j;int nodes=j.field(0,"nodes"),skins=j.field(0,"skins"),skin=j.item(skins,0),joints=j.field(skin,"joints");
  if(skin<0||j.item(skins,1)>=0||j.item(joints,maxBones)>=0||j.item(nodes,maxNodes)>=0)return false;
  for(unsigned i=0;i<maxBones;i++){
   int id=j.item(joints,i);if(id<0)break;unsigned n;if(!j.uintAt(id,n)||n>=maxNodes||joint(n)>=0)return false;
   int node=j.item(nodes,n);if(node<0||!j.absent(node,"matrix"))return false;
   Bone b={n,-1,{0,0,0},{0,0,0,1}};float v[4];
   if(!j.absent(node,"translation")){if(!vector(j,j.field(node,"translation"),v,3)||!Skeleton::boundedVec({v[0],v[1],v[2]},30))return false;b.pos={v[0],v[1],v[2]};}
   if(!j.absent(node,"rotation")){if(!vector(j,j.field(node,"rotation"),v,4))return false;b.rot={v[0],v[1],v[2],v[3]};if(!unitQ(b.rot))return false;}
   if(!j.absent(node,"scale")){if(!vector(j,j.field(node,"scale"),v,3)||v[0]!=1||v[1]!=1||v[2]!=1)return false;}bone[bones++]=b;
  }
  if(!bones)return false;
  for(unsigned i=0;i<maxNodes;i++){int node=j.item(nodes,i);if(node<0)break;int children=j.field(node,"children");if(children==-1)continue;if(children<0||j.t[children].kind!='['||j.item(children,maxNodes)>=0)return false;
   for(unsigned k=0;k<maxNodes;k++){int item=j.item(children,k);if(item<0)break;unsigned child;if(!j.uintAt(item,child)||child>=maxNodes||j.item(nodes,child)<0)return false;
    int c=joint(child),p=joint(i);if(c<0)continue;if(p<0||c==p||bone[c].parent>=0)return false;bone[c].parent=p;
   }
  }
  unsigned roots=0;for(unsigned i=0;i<bones;i++)if(bone[i].parent<0)roots++;RigJoint check[maxBones];if(roots!=1||!evaluate(0,check,maxBones))return false;
  int anim=j.item(j.field(0,"animations"),animationIndex),channels=j.field(anim,"channels"),samplers=j.field(anim,"samplers");if(anim<0||j.item(channels,maxTracks)>=0)return false;
  for(unsigned i=0;i<maxTracks;i++){
   int ch=j.item(channels,i);if(ch<0)break;unsigned sampler,node,input,output;int target=j.field(ch,"target");
   if(!j.uintField(ch,"sampler",sampler)||!j.uintField(target,"node",node))return false;
   int b=joint(node),path=j.field(target,"path"),a=j.item(samplers,sampler);bool rot=j.eq(path,"rotation");
   if(b<0||(!rot&&!j.eq(path,"translation"))||a<0)return false;
   for(unsigned k=0;k<tracks;k++)if(track[k].bone==unsigned(b)&&track[k].rot==rot)return false;
   int inter=j.field(a,"interpolation");bool step=j.eq(inter,"STEP");if(inter!=-1&&!step&&!j.eq(inter,"LINEAR"))return false;
   Access t{},v{};if(!j.uintField(a,"input",input)||!j.uintField(a,"output",output)||!floats(s,input,1,t)||!floats(s,output,rot?4:3,v)||t.count!=v.count)return false;
   auto&tr=track[tracks];tr.bone=unsigned(b);tr.count=t.count;tr.rot=rot;tr.step=step;
   for(unsigned k=0;k<t.count;k++){
    float time=readFloat(t.p+k*t.stride);if(!(time>=0&&time<=600)||(k&&time<=tr.time[k-1]))return false;tr.time[k]=time;
    auto*p=v.p+k*v.stride;Quat q={readFloat(p),readFloat(p+4),readFloat(p+8),rot?readFloat(p+12):0};if(rot?!unitQ(q):!Skeleton::boundedVec({q.x,q.y,q.z},30))return false;tr.val[k]=q;
   }if(tr.time[t.count-1]>duration)duration=tr.time[t.count-1];tracks++;
  }return tracks&&duration>=1.f/60;
 }
 Quat sample(const Track&t,float time)const{
  unsigned k=0;while(k+1<t.count&&t.time[k+1]<=time)k++;
  auto a=t.val[k];if(t.step||k+1==t.count||time<=t.time[k])return a;
  float u=(time-t.time[k])/(t.time[k+1]-t.time[k]);auto b=t.val[k+1];return t.rot?blendQ(a,b,u):Quat{a.x+(b.x-a.x)*u,a.y+(b.y-a.y)*u,a.z+(b.z-a.z)*u,0};
 }
 bool localPose(float time,Vec*pos,Quat*rot)const{
  if(!pos||!rot||!bones||bones>maxBones||tracks>maxTracks||!(time>=0&&time<=600))return false;
  for(unsigned i=0;i<bones;i++){pos[i]=bone[i].pos;rot[i]=bone[i].rot;}
  for(unsigned i=0;i<tracks;i++){auto&t=track[i];if(t.bone>=bones||!t.count||t.count>maxKeys)return false;auto v=sample(t,time);if(t.rot)rot[t.bone]=v;else pos[t.bone]={v.x,v.y,v.z};}
  return true;
 }
 bool compose(const Vec*pos,const Quat*rot,RigJoint*out,unsigned capacity)const{
  if(!pos||!rot||!out||!bones||bones>maxBones||capacity<bones)return false;
  bool done[maxBones]={};
  unsigned n=0;for(unsigned pass=0;pass<bones;pass++)for(unsigned i=0;i<bones;i++){
   if(done[i])continue;int p=bone[i].parent;if(p>=int(bones)||p< -1)return false;
   auto local=basisQ(rot[i]);if(p<0)out[i]={pos[i],local};else{if(!done[p])continue;out[i]={rigAdd(out[p].point,rigTransform(out[p].basis,pos[i])),rigCompose(out[p].basis,local)};}done[i]=true;n++;
  }return n==bones;
 }
 bool evaluate(float time,RigJoint*out,unsigned capacity)const{
  Vec pos[maxBones];Quat rot[maxBones];
  return localPose(time,pos,rot)&&compose(pos,rot,out,capacity);
 }
};
// Bounded clip bank for a single imported skin. All clips share the same
// rest skeleton; blend local transforms before composing the joint hierarchy.
struct ImportedClips{
 static constexpr unsigned maxClips=4;
 static constexpr float fadeSeconds=.25f;
 ImportedRig clip[maxClips];
 unsigned count=0,active=0,previous=0;
 float time=0,oldTime=0,fade=fadeSeconds;
 bool parse(const Importer&s){
  count=0;auto&j=s.j;int a=j.field(0,"animations");
  if(a<0||j.t[a].kind!='['||j.item(a,maxClips)>=0)return false;
  unsigned n=0;
  for(;n<maxClips&&j.item(a,n)>=0;n++)if(!clip[n].parse(s,n))return false;
  if(!n)return false;
  count=n;active=0;reset();return true;
 }
 void reset(){previous=active;time=oldTime=0;fade=fadeSeconds;}
 bool blending()const{return fade<fadeSeconds;}
 bool select(unsigned id,bool playing){
  if(!count||count>maxClips||id>=count||id==active||(playing&&blending()))return false;
  previous=active;oldTime=time;active=id;time=0;fade=playing?0:fadeSeconds;return true;
 }
 static float loop(float t,float duration){while(t>duration)t-=duration;return t;}
 bool advance(float dt){
  if(!count||count>maxClips||active>=count||previous>=count||!(dt>=0&&dt<=1))return false;
  if(!(clip[active].duration>=1.f/60))return false;
  if(blending()&&!(clip[previous].duration>=1.f/60))return false;
  time=loop(time+dt,clip[active].duration);
  if(blending()){oldTime=loop(oldTime+dt,clip[previous].duration);fade+=dt;if(fade>fadeSeconds)fade=fadeSeconds;}
  return true;
 }
 bool evaluate(RigJoint*out,unsigned cap)const{
  if(!count||count>maxClips||active>=count||previous>=count)return false;
  const auto&b=clip[active];
  if(!blending())return b.evaluate(time,out,cap);
  const auto&a=clip[previous];
  Vec p[ImportedRig::maxBones],q[ImportedRig::maxBones];
  Quat r[ImportedRig::maxBones],s[ImportedRig::maxBones];
  if(a.bones!=b.bones||!a.localPose(oldTime,p,r)||!b.localPose(time,q,s))return false;
  float u=fade/fadeSeconds;
  for(unsigned i=0;i<b.bones;i++){
   q[i]={p[i].x+(q[i].x-p[i].x)*u,p[i].y+(q[i].y-p[i].y)*u,p[i].z+(q[i].z-p[i].z)*u};
   s[i]=blendQ(r[i],s[i],u);
  }
  return b.compose(q,s,out,cap);
 }
};
}
