#include <windows.h>
#include <cassert>
#include <cstdio>
#include "texture_wic.h"
static unsigned char pixels[novaTexture::maxBytes];
int main(){
 unsigned w=0,h=0;
 assert(novaTexture::decode(L"sample.png",pixels,sizeof(pixels),w,h)&&w==8&&h==8);
 assert(pixels[0]==240&&pixels[1]==32&&pixels[2]==64&&pixels[3]==255);
 assert(novaTexture::decode(L"sample.jpg",pixels,sizeof(pixels),w,h)&&w==8&&h==8);
 assert(pixels[0]>220&&pixels[1]<55&&pixels[2]>40&&pixels[2]<85&&pixels[3]==255);
 assert(!novaTexture::decode(L"corrupt.png",pixels,sizeof(pixels),w,h));
 assert(!novaTexture::decode(L"large.png",pixels,sizeof(pixels),w,h));
 assert(!novaTexture::decode(L"sample.png",pixels,4,w,h));
 puts("WIC PNG and JPEG RGBA decode, corrupt input, oversized image and buffer bounds passed");
}
