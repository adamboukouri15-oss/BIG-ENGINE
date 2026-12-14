#pragma once
#include "nova_script.h"
#include "nova_theme.h"
// Modeless native text editor. Text is never auto-executed when opening a file.
static H scriptWindow=nullptr,scriptEdit=nullptr,scriptStatus=nullptr,scriptButtons[6]={},scriptBrush=nullptr;
static bool scriptRegistered=false,scriptDirty=false,scriptInitialized=false;
static wchar_t scriptText[novaScript::maxText+1]=L"# NOVA Script / selected object\r\nmove 1 0 0\r\nrotate 45\r\nscale 1 1 1\r\ncolor 0.2 0.6 1\r\n";
static wchar_t scriptInput[novaScript::maxText+1];
static char scriptBytes[novaScript::maxText+1];
static novaScript::Program scriptProgram;
static void scriptNote(P p){if(scriptStatus)SetWindowTextW(scriptStatus,p);}
static void scriptError(unsigned line){
 wchar_t msg[80]=L"Error on line ";unsigned n=14;wchar_t rev[12];unsigned k=0;
 do{rev[k++]=wchar_t('0'+line%10);line/=10;}while(line);
 while(k)msg[n++]=rev[--k];const wchar_t*tail=L" / invalid command or value";while(*tail)msg[n++]=*tail++;msg[n]=0;scriptNote(msg);
}
static bool scriptReadText(unsigned& n){
 if(!scriptEdit)return false;
 int len=GetWindowTextLengthW(scriptEdit);if(len<0||unsigned(len)>novaScript::maxText)return false;
 if(GetWindowTextW(scriptEdit,scriptInput,int(novaScript::maxText+1))!=len)return false;
 n=unsigned(len);for(unsigned i=0;i<n;i++){wchar_t c=scriptInput[i];if(c!=9&&c!=10&&c!=13&&(c<32||c>126)){scriptNote(L"Use ASCII text in this version.");return false;}scriptBytes[i]=char(c);}
 scriptBytes[n]=0;return true;
}
static bool scriptConfirmDiscard(){return !scriptDirty||MessageBoxW(scriptWindow?scriptWindow:wnd,L"Discard unsaved script changes?",L"NOVA Script Editor",0x34)==6;}
static void scriptSet(P text){
 if(scriptEdit)SetWindowTextW(scriptEdit,text);
 scriptDirty=false;
}
static void scriptFile(bool save){
 if(!save&&!scriptConfirmDiscard())return;
 unsigned len=0;if(save&&!scriptReadText(len))return;
 static wchar_t path[1024];path[0]=0;
 OFN o={};o.size=sizeof(o);o.owner=scriptWindow;o.file=path;o.maxFile=1024;o.filter=L"NOVA Script (*.nvs)\0*.nvs\0";o.defExt=L"nvs";o.flags=0x80000|0x800|8|(save?2:0x1000);
 trace(save?"NOVA script save dialog opened\r\n":"NOVA script open dialog opened\r\n");
 if(!(save?GetSaveFileNameW(&o):GetOpenFileNameW(&o))){trace("NOVA script file dialog cancelled\r\n");return;}
 trace("NOVA script file dialog accepted\r\n");
 static WinSceneFile f;f.path=path;bool ok=false;
 if(save){
  if(f.create()){D bytes=0;bool wrote=WriteFile(f.handle,scriptBytes,len,&bytes,nullptr)&&bytes==len;
   bool flushed=wrote&&f.flush();bool closed=f.close();ok=flushed&&closed&&f.replace();if(!ok)f.discard();}
 }else{
  f.handle=CreateFileW(path,0x80000000,1,nullptr,3,0x80,nullptr);
  if(f.handle!=(H)(L)-1){
   D high=0,bytes=0,size=GetFileSize(f.handle,&high);
   ok=!high&&size<=novaScript::maxText&&ReadFile(f.handle,scriptBytes,size,&bytes,nullptr)&&bytes==size;
   bool closed=f.close();ok=ok&&closed;
   if(ok){unsigned n=0;for(unsigned i=0;i<size;i++){
    unsigned char c=scriptBytes[i];if(c!=9&&c!=10&&c!=13&&(c<32||c>126)){ok=false;break;}
    if(c=='\n'&&(i==0||scriptBytes[i-1]!='\r')){if(n>=novaScript::maxText){ok=false;break;}scriptInput[n++]=L'\r';}
    if(n>=novaScript::maxText){ok=false;break;}scriptInput[n++]=wchar_t(c);
   }if(ok){scriptInput[n]=0;scriptSet(scriptInput);}}
  }
 }
 if(ok){scriptDirty=false;scriptNote(save?L"Script saved (.nvs).":L"Script opened. Validate or run manually.");trace(save?"NOVA script saved\r\n":"NOVA script opened\r\n");}
 else {scriptNote(L"File operation failed. Current script preserved.");trace("NOVA script file I/O rejected\r\n");}
}
static void scriptRun(bool apply){
 if(play||game.active){scriptNote(L"Stop Play before running editor scripts.");return;}
 unsigned len=0;if(!scriptReadText(len))return;
 if(!scriptProgram.parse(scriptBytes,len)){scriptError(scriptProgram.errorLine);return;}
 if(!apply){scriptNote(L"Syntax valid. Select a scene object and click Run.");trace("NOVA script validated\r\n");return;}
 if(!scene.count||scene.selected>=scene.count){scriptNote(L"Select an object in the scene first.");return;}
 Object next{};if(!scriptProgram.run(scene.obj[scene.selected],next)){scriptError(scriptProgram.errorLine);return;}
 history.record(scene);scene.obj[scene.selected]=next;dirty=true;lastAction=L"NOVA Script applied to selected object";
 status();InvalidateRect(wnd,nullptr,0);scriptNote(L"Applied to selected object. Use Undo in the scene to revert.");trace("NOVA script applied\r\n");
}
static L scriptProc(H h,U m,W w,L l){
 if(m==0x5){Rect r={};GetClientRect(h,&r);int width=int(r.right),height=int(r.bottom);
  if(scriptEdit)MoveWindow(scriptEdit,12,56,width>24?width-24:1,height>96?height-96:1,1);
  if(scriptStatus)MoveWindow(scriptStatus,12,height>35?height-35:0,width>24?width-24:1,25,1);
  return 0;
 }
 if(m==0x111){unsigned id=unsigned(w)&65535,notify=unsigned(w>>16)&65535;
  if(id==1800&&notify==0x300){scriptDirty=true;scriptNote(L"Modified / validate before Run");return 0;}
  if(id==1801){if(scriptConfirmDiscard()){scriptSet(L"# NOVA Script\r\n");scriptNote(L"New script.");}}
  else if(id==1802)scriptFile(false);
  else if(id==1803)scriptFile(true);
  else if(id==1804)scriptRun(false);
  else if(id==1805)scriptRun(true);
  else if(id==1806)ShowWindow(h,0);
  return 0;
 }
 if(m==0x133||m==0x138){H d=(H)w;SetTextColor(d,novaTheme::text);SetBkColor(d,novaTheme::bg);return (L)scriptBrush;}
 if(m==0x14){Rect r={};GetClientRect(h,&r);if(scriptBrush)FillRect((H)w,&r,scriptBrush);return 1;}
 if(m==0x10){ShowWindow(h,0);return 0;}
 if(m==2){scriptWindow=scriptEdit=scriptStatus=nullptr;for(auto& b:scriptButtons)b=nullptr;if(scriptBrush){DeleteObject(scriptBrush);scriptBrush=nullptr;}return 0;}
 return DefWindowProcW(h,m,w,l);
}
static void openScriptEditor(){
 if(play||game.active)return;
 if(scriptWindow){ShowWindow(scriptWindow,5);SetFocus(scriptEdit);return;}
 H inst=GetModuleHandleW(nullptr);
 if(!scriptRegistered){WC c={};c.proc=scriptProc;c.inst=inst;c.cursor=LoadCursorW(nullptr,(P)32512);c.name=L"NovaScriptEditor";
  if(!RegisterClassW(&c))return;scriptRegistered=true;}
 scriptBrush=CreateSolidBrush(novaTheme::bg);
 if(!scriptBrush)return;
 scriptWindow=CreateWindowExW(0,L"NovaScriptEditor",L"NOVA ENGINE | Script Editor",0x00CF0000,80,80,760,540,wnd,nullptr,inst,nullptr);
 if(!scriptWindow){DeleteObject(scriptBrush);scriptBrush=nullptr;return;}
 const P names[]={L"New",L"Open",L"Save",L"Validate",L"Run selected",L"Close"};
 for(unsigned i=0;i<6;i++){
  scriptButtons[i]=CreateWindowExW(0,L"BUTTON",names[i],0x50010000,12+int(i)*106,12,100,32,scriptWindow,(H)(W)(1801+i),inst,nullptr);
  if(!scriptButtons[i]){DestroyWindow(scriptWindow);return;}
  SendMessageW(scriptButtons[i],0x30,(W)GetStockObject(17),1);
 }
 scriptEdit=CreateWindowExW(0x200,L"EDIT",L"",0x503110C4,12,56,720,390,scriptWindow,(H)(W)1800,inst,nullptr);
 scriptStatus=CreateWindowExW(0,L"STATIC",L"",0x50000000,12,452,720,25,scriptWindow,(H)(W)1807,inst,nullptr);
 if(!scriptEdit||!scriptStatus){DestroyWindow(scriptWindow);return;}
 SendMessageW(scriptEdit,0xC5,novaScript::maxText,0);
 SendMessageW(scriptEdit,0x30,(W)GetStockObject(16),1);
 SendMessageW(scriptStatus,0x30,(W)GetStockObject(17),1);
 scriptSet(scriptText);scriptNote(L"Commands: move / position / rotate / scale / color. ASCII .nvs");
 Rect r={};GetClientRect(scriptWindow,&r);scriptProc(scriptWindow,0x5,0,0);
 ShowWindow(scriptWindow,5);SetFocus(scriptEdit);trace("NOVA script editor opened\r\n");
}
