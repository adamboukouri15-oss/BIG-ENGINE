#pragma once
#include "win_update_transport.h"
static void checkUpdates(){
 if(play){MessageBoxW(wnd,L"Stop Play before checking for updates.",L"NOVA ENGINE | Update Center",0x40);return;}
 trace("Native update center opened\r\n");
 novaUpdate::Package pkg{};novaUpdate::Version current{};
 SetCursor(LoadCursorW(nullptr,(P)32514));
 bool ok=novaUpdate::fetch(pkg)&&novaUpdate::version(NOVA_VERSION,current);
 SetCursor(LoadCursorW(nullptr,(P)32512));
 if(!ok){trace("Native update feed unavailable\r\n");MessageBoxW(wnd,L"Could not read the secure DEV update feed. Check your connection and retry. No package was downloaded.",L"NOVA ENGINE | Update Center",0x30);return;}
 trace("Native update feed verified format\r\n");
 static wchar_t msg[512];unsigned n=0;
 novaUpdate::append(msg,512,n,"Installed DEV: " NOVA_VERSION "\nPublic DEV: ");
 novaUpdate::append(msg,512,n,pkg.versionText);
 if(novaUpdate::compare(pkg.ver,current)<=0){novaUpdate::append(msg,512,n,"\n\nNo newer version available.");MessageBoxW(wnd,msg,L"NOVA ENGINE | Update Center",0x40);return;}
 novaUpdate::append(msg,512,n,"\n\nDownload verified-size/SHA-256 DEV ZIP?\nUnsigned development package. No automatic installation or execution.");
 if(MessageBoxW(wnd,msg,L"NOVA ENGINE | Update Center",0x44)!=6)return;
 static wchar_t dest[1024];n=0;novaUpdate::append(dest,1024,n,"NOVA-ENGINE-V");novaUpdate::append(dest,1024,n,pkg.versionText);novaUpdate::append(dest,1024,n,"-DEV.zip");
 OFN o={};o.size=sizeof(o);o.owner=wnd;o.file=dest;o.maxFile=1024;o.filter=L"ZIP package (*.zip)\0*.zip\0";o.defExt=L"zip";o.flags=0x80000|0x800|8;
 if(!GetSaveFileNameW(&o))return;
 SetCursor(LoadCursorW(nullptr,(P)32514));ok=novaUpdate::download(pkg,dest);SetCursor(LoadCursorW(nullptr,(P)32512));
 trace(ok?"Native update ZIP verified and saved\r\n":"Native update ZIP rejected\r\n");
 MessageBoxW(wnd,ok?L"ZIP saved. Size, SHA-256 and Internet zone marker verified. No automatic installation.":L"Download failed, invalid checksum, existing destination or unsupported file system. No verified ZIP saved. Choose a new local ZIP path and retry.",L"NOVA ENGINE | Update Center",ok?0x40:0x30);
}
