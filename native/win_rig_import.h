#pragma once
static bool importRigDialog(){
 static wchar_t path[1024];path[0]=0;
 OFN o={};o.size=sizeof(o);o.owner=wnd;o.file=path;o.maxFile=1024;
 o.filter=L"glTF animation (*.glb;*.gltf)\0*.glb;*.gltf\0";
 o.flags=0x80000|0x1000|0x800|8;if(!GetOpenFileNameW(&o))return false;
 static unsigned char data[novaGltf::maxFile];
 H f=CreateFileW(path,0x80000000,1,nullptr,3,0x80,nullptr);bool ok=false;
 if(f!=(H)(L)-1){D high=0,n=0,size=GetFileSize(f,&high);
  ok=!high&&size&&size<=sizeof(data)&&ReadFile(f,data,size,&n,nullptr)&&n==size;
  bool closed=CloseHandle(f);ok=ok&&closed&&gltf.prepare(data,size,adjacentBin,path)&&clipScratch.parse(gltf);
 }
 if(ok){
  skinScratch.vertices=skinScratch.triangles=skinScratch.bones=0;
  if(!gltf.j.absent(0,"meshes"))ok=skinScratch.parse(gltf,rigScratch);
 }
 if(!ok){MessageBoxW(wnd,L"Unsupported rig. One skin, up to 32 joints, one root, unit scale, no non-joint parents. 1-4 animations: translation/rotation LINEAR or STEP, 64 keys per channel. Weighted mesh: one identity root mesh node, one triangle primitive, up to 1024 vertices, four influences, valid inverse bind matrices.",L"NOVA Animation",0x10);return false;}
 importedClips=clipScratch;importedSkin=skinScratch;
 trace("glTF skeleton animation imported\r\n");
 if(importedSkin.vertices)trace("glTF weighted mesh imported\r\n");
 return true;
}
