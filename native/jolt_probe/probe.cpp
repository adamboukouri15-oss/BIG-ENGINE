#include "scene_bridge.h"
using namespace novaJolt;
static void require(bool ok,const char* msg){if(!ok){std::fprintf(stderr,"%s\n",msg);std::exit(1);}}
static void ticks(World& w,Scene& s,unsigned n){
 for(unsigned i=0;i<n;i++)require(w.step(),"Step failed");
 require(w.read(s)&&valid(s,9),"Scene readback failed");
}
static Object box(float x,float y,float z,float sx,float sy,float sz,bool dynamic,float angle=0){
 return {x,y,z,sx,sy,sz,.5f,.5f,.5f,angle,0,0,unsigned(dynamic),0};
}
static void run(){
 World w;
 Scene s{};s.magic=MAGIC;s.count=3;
 s.obj[0]=box(0,-.5f,0,20,1,20,false);
 s.obj[1]=box(0,4,0,1,1,1,true);
 s.obj[2]=box(4,1,0,1,2,3,false,45);
 require(w.load(s)&&w.size()==3,"Load failed");
 ticks(w,s,240);
 float settled=s.obj[1].y;
 require(std::fabs(settled-.5f)<.05f,"Floor contact failed");
 require(!w.impulse(0,0,5,0)&&!w.impulse(3,0,5,0),"Invalid impulse accepted");
 require(w.impulse(1,0,5,0),"Impulse rejected");
 ticks(w,s,5);
 std::printf("Box settled %.4f, after impulse %.4f, vy %.4f\n",settled,s.obj[1].y,s.obj[1].vy);
 require(s.obj[1].y>settled+.1f&&s.obj[1].vy>1,"Mass-normalized impulse failed");
 ticks(w,s,240);
 require(std::fabs(s.obj[1].y-.5f)<.05f,"Box did not settle again");
 // Capsule dimensions must fit the existing scene layout. Lock angular movement.
 s.obj[1]=box(0,3,0,.8f,1.8f,.8f,true);
 s.obj[2]=box(3,1,0,1,2,5,false);
 require(w.load(s,1),"Capsule load failed");ticks(w,s,180);
 require(std::fabs(s.obj[1].y-.9f)<.06f,"Capsule floor failed");
 for(unsigned i=0;i<90;i++){require(w.velocity(1,4,0,0),"Motor command failed");ticks(w,s,1);}
 std::printf("Capsule stopped at x %.4f\n",s.obj[1].x);
 require(s.obj[1].x>1&&s.obj[1].x<2.15f,"Capsule wall collision failed");
 require(w.impulse(1,0,5,0),"Capsule impulse rejected");ticks(w,s,5);
 require(s.obj[1].y>1.02f,"Capsule jump failed");
 require(!w.load(s,0),"Static capsule accepted");
 w.clear();require(w.size()==0&&!w.velocity(1,1,0,0),"Clear failed");
 require(w.load(s,1),"Reload failed");w.clear();
 std::puts("Jolt bridge: floor, mass, impulse, capsule collision, scene sync and reset passed");
}
int main(){JPH::RegisterDefaultAllocator();JPH::Factory::sInstance=new JPH::Factory();JPH::RegisterTypes();run();JPH::UnregisterTypes();delete JPH::Factory::sInstance;JPH::Factory::sInstance=nullptr;}
