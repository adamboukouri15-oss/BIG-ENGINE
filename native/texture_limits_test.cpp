#include "texture_limits.h"
#include <cassert>
#include <cstdio>
int main(){
 using namespace novaTexture;
 assert(bytes(1024,1024)==4194304&&bytes(1,1)==4);
 assert(!bytes(0,1)&&!bytes(1025,1)&&!bytes(0xffffffff,0xffffffff));
 unsigned char png[]={137,80,78,71,13,10,26,10},jpg[]={255,216,255,0,0,0,0,0};
 assert(signature(png,8)&&signature(jpg,8)&&!signature(png,7));
 png[4]=0;assert(!signature(png,8)&&!signature(nullptr,8));
 puts("Texture input bounds and signatures passed");
}
