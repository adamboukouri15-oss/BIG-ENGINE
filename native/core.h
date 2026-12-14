#pragma once
struct Object {float x,y,z,sx,sy,sz,r,g,b,angle,vy; unsigned kind,dynamic,material;};
struct Scene {unsigned magic,count,selected; Object obj[128];};
static constexpr unsigned MAGIC=0x38474942;
inline bool finiteRange(float x,float max){return x>=-max&&x<=max;}
inline bool valid(const Scene& s,unsigned maxKind=1){if(s.magic!=MAGIC||s.count>128||(s.count&&s.selected>=s.count))return false;for(unsigned i=0;i<s.count;i++){const Object&o=s.obj[i];if(!finiteRange(o.x,1000)||!finiteRange(o.y,1000)||!finiteRange(o.z,1000)||!finiteRange(o.angle,36000)||!finiteRange(o.vy,1000)||!(o.sx>=.1f&&o.sx<=30&&o.sy>=.1f&&o.sy<=30&&o.sz>=.1f&&o.sz<=30)||!(o.r>=0&&o.r<=1&&o.g>=0&&o.g<=1&&o.b>=0&&o.b<=1)||o.kind>maxKind||o.dynamic>1||o.material>4)return false;}return true;}
inline bool add(Scene& s,unsigned kind){if(s.count==128)return false;unsigned i=s.count++;s.selected=i;s.obj[i]={float(i%5)-2,1,float(i/5%5)-2,1,1,1,.30f,.65f,.88f,0,0,kind,0};return true;}
inline void demo(Scene& s){s.magic=MAGIC;s.count=0;s.selected=0;add(s,0);s.obj[0]={-1,3,0,1,1,1,.24f,.64f,.9f,0,0,0,1};add(s,1);s.obj[1]={1,.6f,0,1.2f,1.2f,1.2f,.95f,.58f,.24f,0,0,1,0};add(s,0);s.obj[2]={0,.35f,-2,3,.7f,1.5f,.43f,.56f,.62f,0,0,0,0};s.selected=0;}
inline void erase(Scene&s){if(!s.count)return;for(unsigned i=s.selected+1;i<s.count;i++)s.obj[i-1]=s.obj[i];--s.count;if(s.selected>=s.count)s.selected=s.count?s.count-1:0;}
inline float ab(float v){return v<0?-v:v;}
inline void step(Scene&s,float dt){for(unsigned i=0;i<s.count;i++){Object&o=s.obj[i];if(!o.dynamic)continue;float old=o.y;o.vy-=9.81f*dt;if(o.vy < -30)o.vy=-30;o.y+=o.vy*dt;float floor=o.sy*.5f;for(unsigned j=0;j<s.count;j++){if(i==j)continue;const Object&b=s.obj[j];if(ab(o.x-b.x)>=(o.sx+b.sx)*.5f||ab(o.z-b.z)>=(o.sz+b.sz)*.5f)continue;float top=b.y+(b.sy+o.sy)*.5f;if(old>=top-.001f&&o.y<=top&&top>floor)floor=top;}if(o.y<floor){o.y=floor;o.vy=0;}}}
