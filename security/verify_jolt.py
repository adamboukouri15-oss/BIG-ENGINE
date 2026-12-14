"""Additional checks for the standard-runtime Jolt editor, not a replacement for native verification."""
import pathlib, struct, sys, re
root=pathlib.Path(__file__).resolve().parents[1]
p=pathlib.Path(sys.argv[1]);b=p.read_bytes()
def req(ok,msg):
    if not ok: raise SystemExit(msg)
def n(off,fmt='I'):
    return struct.unpack_from('<'+fmt,b,off)[0]
req(1024<=len(b)<=20*1024*1024 and b[:2]==b'MZ','Invalid executable size or magic')
pe=n(60);o=pe+24
req(b[pe:pe+6]==b'PE\0\0d\x86' and n(o,'H')==523,'Expected x64 PE32+')
req(n(o+68,'H')==2 and n(o+70,'H')&0x160==0x160,'Missing GUI, DEP or ASLR')
req(n(o+112+4*8,'Q')==0 and n(o+112+5*8,'Q')!=0,'Unexpected certificate or absent relocations')
table=o+n(pe+20,'H');end=0;sections=[]
for i in range(n(pe+6,'H')):
    s=table+i*40;name=b[s:s+8].rstrip(b'\0');flags=n(s+36)
    req(flags&0xa0000000!=0xa0000000,'Writable executable section')
    start,size=n(s+20),n(s+16)
    req(not size or start+size<=len(b),'Truncated section')
    end=max(end,start+size);sections.append(name)
req(end==len(b) and b'.text' in sections and b'.reloc' in sections,'Unexpected overlay or missing sections')
version=(root/'native/version.txt').read_text().strip()
req(re.fullmatch(r'[0-9]{1,5}\.[0-9]{1,5}\.[0-9]{1,5}',version),'Bad version')
req(p.name=='NOVA_ENGINE_V'+version.replace('.','_')+'_Jolt_Editor.exe','Bad filename')
req(b'WinHttpOpen' in b and b'BCryptHashData' in b and ':Zone.Identifier'.encode('utf-16-le') in b,'Native updater missing')
req('/adamboukouri15-oss/NOVA-ENGINE/update-feed/dev-latest.txt'.encode('utf-16-le') in b,'Native feed changed')
req('-EncodedCommand'.encode('utf-16-le') not in b,'Legacy updater embedded')
req(('NOVA ENGINE V'+version).encode('utf-16-le') in b,'Missing version')
req(b'Jolt editor simulation step passed' in b,'Missing Jolt runtime trace')
print('Jolt editor x64 PE, mitigations, version and updater verified')
