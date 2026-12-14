// Isolated compatibility test: use NOVA scene data without modifying the editor.
#include <Jolt/Jolt.h>
#include <Jolt/RegisterTypes.h>
#include <Jolt/Core/Factory.h>
#include <Jolt/Core/TempAllocator.h>
#include <Jolt/Core/JobSystemThreadPool.h>
#include <Jolt/Physics/PhysicsSystem.h>
#include <Jolt/Physics/Body/BodyCreationSettings.h>
#include <Jolt/Physics/Collision/Shape/BoxShape.h>
#include "../core.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
namespace {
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
void require(bool ok,const char* msg){if(!ok){std::fprintf(stderr,"%s\n",msg);std::exit(1);}}
void run(){
 Layers layers;Pairs pairs;Broad broad;
 TempAllocatorImpl scratch(8*1024*1024);
 JobSystemThreadPool jobs(cMaxPhysicsJobs,cMaxPhysicsBarriers,1);
 PhysicsSystem world;
 world.Init(256,0,4096,4096,layers,broad,pairs);
 world.SetGravity(Vec3(0,-9.81f,0));
 auto& api=world.GetBodyInterface();
 auto add=[&](const Object& o){
  const bool dyn=o.dynamic!=0;
  BodyCreationSettings settings(new BoxShape(Vec3(o.sx*.5f,o.sy*.5f,o.sz*.5f),.02f),
   RVec3(o.x,o.y,o.z),Quat::sRotation(Vec3::sAxisY(),o.angle*.01745329252f),
   dyn?EMotionType::Dynamic:EMotionType::Static,dyn?movingLayer:fixedLayer);
  settings.mFriction=.5f;settings.mRestitution=0;
  BodyID id=api.CreateAndAddBody(settings,dyn?EActivation::Activate:EActivation::DontActivate);
  require(!id.IsInvalid(),"Body creation failed");return id;
 };
 Scene scene{};scene.magic=MAGIC;scene.count=3;
 scene.obj[0]={0,-.5f,0,20,1,20,.5f,.5f,.5f,0,0,0,0,0};
 scene.obj[1]={0,4,0,1,1,1,.5f,.5f,.5f,0,0,0,1,0};
 scene.obj[2]={4,1,0,1,2,3,.5f,.5f,.5f,45,0,0,0,0};
 BodyID ids[3]={add(scene.obj[0]),add(scene.obj[1]),add(scene.obj[2])};
 world.OptimizeBroadPhase();
 for(int i=0;i<240;i++)require(world.Update(1.f/60,1,&scratch,&jobs)==EPhysicsUpdateError::None,"Update failed");
 auto pos=api.GetPosition(ids[1]);
 scene.obj[1].x=float(pos.GetX());scene.obj[1].y=float(pos.GetY());scene.obj[1].z=float(pos.GetZ());
 require(std::fabs(scene.obj[1].y-.5f)<.05f,"Dynamic body did not settle on floor");
 require(valid(scene),"NOVA scene roundtrip failed");
 api.AddImpulse(ids[1],Vec3(0,5,0));
 for(int i=0;i<5;i++)require(world.Update(1.f/60,1,&scratch,&jobs)==EPhysicsUpdateError::None,"Impulse update failed");
 require(api.GetPosition(ids[1]).GetY()>.51f,"Impulse did not move body");
 for(auto id:ids){api.RemoveBody(id);api.DestroyBody(id);}
 std::puts("Jolt probe: NOVA boxes, fixed step, floor contact, impulse and scene readback passed");
}
}
int main(){JPH::RegisterDefaultAllocator();JPH::Factory::sInstance=new JPH::Factory();JPH::RegisterTypes();run();JPH::UnregisterTypes();delete JPH::Factory::sInstance;JPH::Factory::sInstance=nullptr;}
