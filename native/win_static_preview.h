#pragma once
#include "static_preview.h"
static novaGltf::StaticPreview staticModel,staticScratch;
static bool staticModelVisible=false;
static float staticModelX=0,staticModelZ=0;
static bool openStaticPreview(){
 static wchar_t path[1024];path[0]=0;
 OFN o={};o.size=sizeof(o);o.owner=wnd;o.file=path;o.maxFile=1024;
 o.filter=L"glTF models (*.glb;*.gltf)\0*.glb;*.gltf\0";
 o.flags=0x80000|0x1000|0x800|8;if(!GetOpenFileNameW(&o))return false;
 static unsigned char data[novaGltf::maxFile];
 H f=CreateFileW(path,0x80000000,1,nullptr,3,0x80,nullptr);bool ok=false;
 if(f!=(H)(L)-1){D high=0,n=0,size=GetFileSize(f,&high);
  ok=!high&&size&&size<=sizeof(data)&&ReadFile(f,data,size,&n,nullptr)&&n==size;
  bool closed=CloseHandle(f);ok=ok&&closed&&gltf.prepare(data,size,adjacentBin,path)&&staticScratch.parse(gltf);
 }
 if(!ok){MessageBoxW(wnd,L"Full-detail preview requires one static uncompressed triangle primitive, one identity mesh node, no rig or animations, up to 16384 vertices and 16384 triangles, valid optional float UVs and an 8 MiB file (4 MiB BIN).",L"NOVA ENGINE | Static preview",0x10);return false;}
 staticModel=staticScratch;staticModelVisible=true;staticModelX=panx;staticModelZ=panz;
 trace("Full detail static glTF preview imported\r\n");
 if(staticModel.hasUV)trace("Static preview UVs retained\r\n");
 return true;
}
