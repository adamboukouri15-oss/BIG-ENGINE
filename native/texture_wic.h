#pragma once
#include "texture_limits.h"
// WIC via the Windows x64 COM ABI; system DLL only. No external codec dependency.
namespace novaTexture {
struct Guid{unsigned a;unsigned short b,c;unsigned char d[8];};
static_assert(sizeof(Guid)==16);
static constexpr Guid factoryClass={0xcacaf262,0x9370,0x4615,{0xa1,0x3b,0x9f,0x55,0x39,0xda,0x4c,0x0a}};
static constexpr Guid factoryInterface={0xec5ec8a9,0xc395,0x4314,{0x9c,0x77,0x54,0xd7,0xa9,0x35,0xff,0x70}};
static constexpr Guid rgba={0xf5c7ad2d,0x6a8d,0x43dd,{0xa7,0xa8,0xa2,0x99,0x35,0x26,0x1a,0xe9}};
template<class F> static F call(void* o,unsigned i){return reinterpret_cast<F>((*reinterpret_cast<void***>(o))[i]);}
static void release(void* o){if(o)call<unsigned long(*)(void*)>(o,2)(o);}
static bool decode(const wchar_t* path,unsigned char* pixels,unsigned capacity,unsigned& w,unsigned& h){
 if(!pixels)return false;
 auto file=CreateFileW(path,0x80000000,1,nullptr,3,0x80,nullptr);
 if(file==(void*)-1)return false;
 unsigned long high=0,n=0,size=GetFileSize(file,&high);
 unsigned char magic[8]={};
 bool ok=!high&&size>=8&&size<=maxFile&&ReadFile(file,magic,8,&n,nullptr)&&n==8&&signature(magic,8);
 if(!CloseHandle(file)||!ok)return false;
 auto dll=LoadLibraryExW(L"ole32.dll",nullptr,0x800);
 if(!dll)return false;
 auto init=reinterpret_cast<long(*)(void*,unsigned)>(GetProcAddress(dll,"CoInitializeEx"));
 auto uninit=reinterpret_cast<void(*)()>(GetProcAddress(dll,"CoUninitialize"));
 auto create=reinterpret_cast<long(*)(const Guid*,void*,unsigned,const Guid*,void**)>(GetProcAddress(dll,"CoCreateInstance"));
 if(!init||!uninit||!create){FreeLibrary(dll);return false;}
 long hr=init(nullptr,2);
 bool initialized=hr>=0;
 if(!initialized&&static_cast<unsigned long>(hr)!=0x80010106ul){FreeLibrary(dll);return false;}
 void *factory=nullptr,*decoder=nullptr,*frame=nullptr,*converter=nullptr;
 unsigned width=0,height=0;
 ok=create(&factoryClass,nullptr,1,&factoryInterface,&factory)>=0&&factory
  &&call<long(*)(void*,const wchar_t*,const Guid*,unsigned,unsigned,void**)>(factory,3)(factory,path,nullptr,0x80000000,0,&decoder)>=0&&decoder
  &&call<long(*)(void*,unsigned,void**)>(decoder,13)(decoder,0,&frame)>=0&&frame
  &&call<long(*)(void*,unsigned*,unsigned*)>(frame,3)(frame,&width,&height)>=0
  &&bytes(width,height)&&bytes(width,height)<=capacity
  &&call<long(*)(void*,void**)>(factory,10)(factory,&converter)>=0&&converter
  &&call<long(*)(void*,void*,const Guid*,unsigned,void*,double,unsigned)>(converter,8)(converter,frame,&rgba,0,nullptr,0,0)>=0
  &&call<long(*)(void*,const void*,unsigned,unsigned,unsigned char*)>(converter,7)(converter,nullptr,width*4,bytes(width,height),pixels)>=0;
 release(converter);release(frame);release(decoder);release(factory);
 if(initialized)uninit();FreeLibrary(dll);
 if(ok){w=width;h=height;}return ok;
}
}
