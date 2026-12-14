#include "scene_bridge.h"
#include "../jolt_editor_api.h"
#include <new>
static novaJolt::World* active=nullptr;
static bool registered=false;
extern "C" void novaJoltStop(){
 delete active;active=nullptr;
 if(registered){JPH::UnregisterTypes();delete JPH::Factory::sInstance;JPH::Factory::sInstance=nullptr;registered=false;}
}
extern "C" bool novaJoltStart(const Scene* s){
 if(!s)return false;novaJoltStop();
 try{
  JPH::RegisterDefaultAllocator();JPH::Factory::sInstance=new JPH::Factory();JPH::RegisterTypes();registered=true;
  active=new novaJolt::World();
  if(!active->load(*s,-1,true)){novaJoltStop();return false;}
  return true;
 }catch(...){novaJoltStop();return false;}
}
extern "C" bool novaJoltStep(Scene* s,float g,float f,float b){
 if(!s||!active)return false;
 try{return active->configure(g,f,b)&&active->step()&&active->read(*s);}catch(...){return false;}
}
extern "C" bool novaJoltKick(unsigned i,unsigned axis,float v){
 if(!active)return false;try{return active->kick(i,axis,v);}catch(...){return false;}
}
