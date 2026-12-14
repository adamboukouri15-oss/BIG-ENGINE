#pragma once
// Uses the existing atomic scene-file temporary/rename implementation.
static void animationFile(bool save){
 if(play)return;
 if(save&&!animationClip.mask){
  MessageBoxW(wnd,L"Capture at least one key before saving.",L"NOVA Animation",0x40);return;
 }
 static wchar_t path[1024];path[0]=0;
 OFN o={};o.size=sizeof(o);o.owner=wnd;o.file=path;o.maxFile=1024;
 o.filter=L"NOVA Animation (*.nva)\0*.nva\0";o.defExt=L"nva";
 o.flags=0x80000|0x800|(save?2:0x1000);
 if(!(save?GetSaveFileNameW(&o):GetOpenFileNameW(&o)))return;
 static WinSceneFile f;f.path=path;AnimFile wire{};
 bool ok=false;
 if(save){
  if(wire.pack(animationClip)&&f.create()){
   D bytes=0;
   bool written=WriteFile(f.handle,&wire,sizeof(wire),&bytes,nullptr)&&bytes==sizeof(wire);
   bool flushed=written&&f.flush();bool closed=f.close();
   ok=flushed&&closed&&f.replace();if(!ok)f.discard();
  }
 }else{
  f.handle=CreateFileW(path,0x80000000,1,nullptr,3,0x80,nullptr);
  if(f.handle!=(void*)-1){
   D high=0,bytes=0;
   bool read=GetFileSize(f.handle,&high)==sizeof(wire)&&!high&&ReadFile(f.handle,&wire,sizeof(wire),&bytes,nullptr)&&bytes==sizeof(wire);
   bool closed=f.close();ok=read&&closed&&wire.unpack(animationClip);
  }
 }
 if(ok){
  lastAction=save?L"Animation clip saved":L"Animation clip loaded";
  trace(save?"Animation clip saved\r\n":"Animation clip loaded\r\n");
 }else{
  MessageBoxW(wnd,L"Clip I/O failed or invalid NVA1 data. Existing clip preserved.",L"NOVA Animation",0x10);
  trace("Animation clip I/O rejected\r\n");
 }
 InvalidateRect(wnd,nullptr,0);
}
