#include <Jolt/Jolt.h>
#include <Jolt/RegisterTypes.h>
#include <Jolt/Core/Factory.h>
#include <Jolt/Core/TempAllocator.h>
#include <Jolt/Core/JobSystemThreadPool.h>
#include <Jolt/Physics/PhysicsSystem.h>
#include <Jolt/Physics/Body/BodyCreationSettings.h>
#include <Jolt/Physics/Collision/Shape/BoxShape.h>
#include <Jolt/Physics/Collision/Shape/CapsuleShape.h>
#include <Jolt/Physics/Body/MotionProperties.h>
#include "../core.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
namespace novaJolt {
using namespace JPH;
constexpr ObjectLayer fixedLayer=0, movingLayer=1;
class Layers final:public BroadPhaseLayerInterface {
 public:
 uint GetNumBroadPhaseLayers() const override {return 2;}
 BroadPhaseLayer GetBroadPhaseLayer(ObjectLayer l) const override {return BroadPhaseLayer(uint8(l));}
#if defined(JPH_EXTERNAL_PROFILE) || defined(JPH_PROFILE_ENABLED)
 const char* GetBroadPhaseLayerName(BroadPhaseLayer l) const override {return l==BroadPhaseLayer(0)?"Static":"Dynamic";}
#endif
};
class Pairs final:public ObjectLayerPairFilter {
 public: bool ShouldCollide(ObjectLayer a,ObjectLayer b)const override{return a==movingLayer||b==movingLayer;}
};
class Broad final:public ObjectVsBroadPhaseLayerFilter {
 public: bool ShouldCollide(ObjectLayer a,BroadPhaseLayer b)const override{return a==movingLayer||b==BroadPhaseLayer(1);}
};

// Reusable scene adapter. This translation unit uses the normal C++ runtime,
// not the freestanding Win32 editor. No Jolt types in serialized Scene records.
class World {
 Layers layers;Pairs pairs;Broad broad;
 TempAllocatorImpl scratch{8*1024*1024};
 JobSystemThreadPool jobs{cMaxPhysicsJobs,cMaxPhysicsBarriers,1};
 PhysicsSystem world;
 BodyID ids[128];
 unsigned count=0;
 bool dynamic[128]={};
 public:
 World(){world.Init(256,0,4096,4096,layers,broad,pairs);world.SetGravity(Vec3(0,-9.81f,0));}
 World(const World&)=delete;
 World& operator=(const World&)=delete;
 ~World(){clear();}
 void clear(){
  auto& api=world.GetBodyInterface();
  for(unsigned i=0;i<count;i++){api.RemoveBody(ids[i]);api.DestroyBody(ids[i]);}
  count=0;
 }
 bool load(const Scene& s,int capsule=-1){
  if(!valid(s,9)||capsule>=int(s.count)||capsule< -1)return false;
  if(capsule>=0){
   const auto& o=s.obj[capsule];
   if(!o.dynamic||ab(o.sx-o.sz)>.0001f||o.sy<=o.sx+.01f)return false;
  }
  clear();
  auto& api=world.GetBodyInterface();
  for(unsigned i=0;i<s.count;i++){
   const Object& o=s.obj[i];const bool dyn=o.dynamic!=0;
   RefConst<Shape> shape;
   if(int(i)==capsule)shape=new CapsuleShape((o.sy-o.sx)*.5f,o.sx*.5f);
   else shape=new BoxShape(Vec3(o.sx*.5f,o.sy*.5f,o.sz*.5f),.02f);
   BodyCreationSettings settings(shape.GetPtr(),RVec3(o.x,o.y,o.z),Quat::sRotation(Vec3::sAxisY(),o.angle*.01745329252f),dyn?EMotionType::Dynamic:EMotionType::Static,dyn?movingLayer:fixedLayer);
   settings.mFriction=.5f;settings.mRestitution=0;
   if(dyn){
    settings.mOverrideMassProperties=EOverrideMassProperties::CalculateInertia;
    float mass=o.sx*o.sy*o.sz;
    settings.mMassPropertiesOverride.mMass=mass<.25f?.25f:mass>100.f?100.f:mass;
    settings.mMotionQuality=EMotionQuality::LinearCast;
    // Legacy Scene stores yaw only; do not simulate unrepresentable pitch/roll.
    settings.mAllowedDOFs=EAllowedDOFs::TranslationX|EAllowedDOFs::TranslationY|EAllowedDOFs::TranslationZ|EAllowedDOFs::RotationY;
    if(int(i)==capsule)settings.mAllowedDOFs=EAllowedDOFs::TranslationX|EAllowedDOFs::TranslationY|EAllowedDOFs::TranslationZ;
   }
   BodyID id=api.CreateAndAddBody(settings,dyn?EActivation::Activate:EActivation::DontActivate);
   if(id.IsInvalid()){clear();return false;}
   ids[count]=id;dynamic[count]=dyn;++count;
  }
  world.OptimizeBroadPhase();return true;
 }
 unsigned size()const{return count;}
 bool step(float dt=1.f/60){
  return dt>0&&dt<=.05f&&world.Update(dt,1,&scratch,&jobs)==EPhysicsUpdateError::None;
 }
 bool impulse(unsigned i,float x,float y,float z){
  if(i>=count||!dynamic[i]||!finiteRange(x,100)||!finiteRange(y,100)||!finiteRange(z,100))return false;
  auto& api=world.GetBodyInterface();api.ActivateBody(ids[i]);api.AddImpulse(ids[i],Vec3(x,y,z));return true;
 }
 bool velocity(unsigned i,float x,float y,float z){
  if(i>=count||!dynamic[i]||!finiteRange(x,40)||!finiteRange(y,40)||!finiteRange(z,40))return false;
  world.GetBodyInterface().SetLinearVelocity(ids[i],Vec3(x,y,z));return true;
 }
 bool read(Scene& s){
  if(s.count!=count||!valid(s,9))return false;
  auto& api=world.GetBodyInterface();
  for(unsigned i=0;i<count;i++)if(dynamic[i]){
   auto p=api.GetPosition(ids[i]);auto v=api.GetLinearVelocity(ids[i]);
   Vec3 x=api.GetRotation(ids[i])*Vec3::sAxisX();
   float yaw=std::atan2(-x.GetZ(),x.GetX())*57.2957795f;
   if(!finiteRange(float(p.GetX()),1000)||!finiteRange(float(p.GetY()),1000)||!finiteRange(float(p.GetZ()),1000)||!finiteRange(v.GetY(),1000)||!finiteRange(yaw,36000))return false;
  }
  for(unsigned i=0;i<count;i++)if(dynamic[i]){
   auto p=api.GetPosition(ids[i]);auto v=api.GetLinearVelocity(ids[i]);Vec3 x=api.GetRotation(ids[i])*Vec3::sAxisX();
   auto& o=s.obj[i];o.x=float(p.GetX());o.y=float(p.GetY());o.z=float(p.GetZ());o.vy=v.GetY();o.angle=std::atan2(-x.GetZ(),x.GetX())*57.2957795f;
  }
  return true;
 }
};
}
