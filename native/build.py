import pathlib,subprocess,struct,json,re
p=pathlib.Path(__file__).parent
out=p/'build';out.mkdir(exist_ok=True)
(out/'depot_data.h').write_text('static constexpr char depot[] = '+json.dumps((p/'samples/Depot.obj').read_text())+';')
version=(p/'version.txt').read_text().strip()
assert re.fullmatch(r'[0-9]{1,5}\.[0-9]{1,5}\.[0-9]{1,5}',version), 'Invalid NOVA version'
slug=version.replace('.','_')
(out/'nova_version.h').write_text(
    '#pragma once\n#define NOVA_VERSION "'+version+'"\n#define NOVA_VERSION_W L"'+version+'"\n'
    '#define NOVA_LOG_W L"NOVA_ENGINE_V'+slug+'.log"\n',encoding='ascii')
template=(p/'update.ps1').read_text(encoding='utf-8')
assert template.count('@NOVA_VERSION@')==1, 'Updater version token missing or duplicated'
script=template.replace('@NOVA_VERSION@',version)
assert len(script.encode('utf-16-le'))//2<11850, 'Encoded updater exceeds command buffer'
(out/'update_script.h').write_text('static const wchar_t updateScript[] = L'+json.dumps(script)+';\n',encoding='utf-8')
if '--headers-only' in __import__('sys').argv: raise SystemExit(0)
libs={'kernel32':'LoadLibraryExW FreeLibrary GetProcAddress QueryPerformanceFrequency QueryPerformanceCounter GetCurrentProcess K32GetProcessMemoryInfo MoveFileExW DeleteFileW SetUnhandledExceptionFilter GetTempPathW SetFilePointerEx FlushFileBuffers GetTickCount64 GetModuleHandleW ExitProcess CreateFileW WriteFile ReadFile CloseHandle GetFileSize GetSystemDirectoryW GetCurrentProcessId CreateProcessW GetExitCodeProcess','user32':'GetCursorPos DestroyMenu TrackPopupMenu RegisterClassW CreateWindowExW DefWindowProcW ShowWindow UpdateWindow GetMessageW PeekMessageW SetCursor TranslateMessage DispatchMessageW PostQuitMessage GetDC ReleaseDC GetClientRect SetTimer KillTimer SetWindowTextW LoadCursorW LoadIconW CreateMenu CreatePopupMenu AppendMenuW MessageBoxW DestroyWindow ValidateRect GetKeyState InvalidateRect BeginPaint EndPaint FillRect DrawTextW SetCapture ReleaseCapture SetFocus','gdi32':'CreateDIBSection GdiFlush CreateFontW CreateCompatibleDC CreateCompatibleBitmap SelectObject DeleteObject DeleteDC BitBlt GetStockObject SetDCBrushColor SetDCPenColor Polygon MoveToEx LineTo SaveDC RestoreDC SetViewportOrgEx IntersectClipRect SetTextColor SetBkMode','comdlg32':'GetOpenFileNameW GetSaveFileNameW ChooseColorW'}
for name, funcs in libs.items():
 d=out/(name+'.def');d.write_text('LIBRARY '+name+'.dll\nEXPORTS\n '+'\n '.join(funcs.split())+'\n');subprocess.run(['lld-link','/lib','/machine:x64','/def:'+str(d),'/out:'+str(out/(name+'.lib'))],check=True)
subprocess.run(['clang++','--target=x86_64-pc-windows-msvc','-std=c++17','-O2','-ffreestanding','-fno-builtin','-fno-exceptions','-fno-rtti','-fno-stack-protector','-I',str(out),'-c',str(p/'main.cpp'),'-o',str(out/'main.obj')],check=True)
subprocess.run(['lld-link','/timestamp:0','/entry:entry','/subsystem:windows','/nodefaultlib','/machine:x64','/out:'+str(out/'base.exe'),str(out/'main.obj'),*[str(out/(name+'.lib')) for name in libs]],check=True)
# Build icon PE resource tree from original supplied ICO.
s=struct;raw=(p/'BIG_ENGINE.ico').read_bytes();count=s.unpack_from('<H',raw,4)[0];icons=[];group=bytearray(s.pack('<HHH',0,1,count))
for i in range(count):
 w,h,c,z,planes,bpp,sz,off=s.unpack_from('<BBBBHHII',raw,6+16*i);icons.append(raw[off:off+sz]);group+=s.pack('<BBBBHHIH',w,h,c,z,1,32,sz,i+1)
b=bytearray((out/'base.exe').read_bytes());pe=s.unpack_from('<I',b,60)[0];o=pe+24;st=o+s.unpack_from('<H',b,pe+20)[0];n=s.unpack_from('<H',b,pe+6)[0];R=s.unpack_from('<I',b,o+56)[0];buf=bytearray()
def alloc(n):
 pos=len(buf);buf.extend(b'\0'*n);return pos
def directory(n):return alloc(16+8*n)
def fill(off,entries):
 s.pack_into('<IIHHHH',buf,off,0,0,0,0,0,len(entries))
 for i,(id,child,isd) in enumerate(entries):s.pack_into('<II',buf,off+16+i*8,id,child|(0x80000000 if isd else 0))
root=directory(2);types=[];leaves=[]
for t,items in [(3,icons),(14,[bytes(group)])]:
 td=directory(len(items));types.append((t,td,True));names=[]
 for i,data in enumerate(items,1):
  d=directory(1);names.append((i,d,True));leaf=alloc(16);fill(d,[(1033,leaf,False)]);leaves.append((leaf,data))
 fill(td,names)
fill(root,types)
for leaf,data in leaves:
 while len(buf)%4:buf.append(0)
 pos=alloc(len(data));buf[pos:pos+len(data)]=data;s.pack_into('<IIII',buf,leaf,R+pos,len(data),0,0)
align=lambda n,a:(n+a-1)//a*a
fa=s.unpack_from('<I',b,o+36)[0];sa=s.unpack_from('<I',b,o+32)[0];assert st+40*(n+1)<=s.unpack_from('<I',b,o+60)[0]
ptr=align(len(b),fa);rs=align(len(buf),fa);b.extend(b'\0'*(ptr-len(b)));b.extend(buf);b.extend(b'\0'*(rs-len(buf)));s.pack_into('<H',b,pe+6,n+1);s.pack_into('<I',b,o+8,s.unpack_from('<I',b,o+8)[0]+rs);s.pack_into('<I',b,o+56,align(R+len(buf),sa));s.pack_into('<II',b,o+112+2*8,R,len(buf));s.pack_into('<8s6I2HI',b,st+40*n,b'.rsrc\0\0\0',len(buf),R,rs,ptr,0,0,0,0,0x40000040)
(out/('NOVA_ENGINE_V'+slug+'_Native_Editor.exe')).write_bytes(b)
