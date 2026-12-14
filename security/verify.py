"""Validate the unsigned candidate before signing. Never run the input."""
import hashlib
from pathlib import Path
import re
import struct
import subprocess
import sys

root = Path(__file__).resolve().parents[1]
path = Path(sys.argv[1])
data = path.read_bytes()


def require(ok, reason):
    if not ok:
        raise SystemExit(reason)


def number(offset, fmt='I'):
    return struct.unpack_from('<' + fmt, data, offset)[0]


require(1024 <= len(data) <= 20971520 and data[:2] == b'MZ', 'Invalid image')
pe = number(60)
opt = pe + 24
require(data[pe:pe+6] == b'PE\0\0d\x86' and number(opt, 'H') == 523, 'Not PE32+ x64')
require(number(opt+68, 'H') == 2, 'Expected Windows GUI')
require(number(opt+70, 'H') & 0x160 == 0x160, 'ASLR or DEP missing')
require(number(opt+112+4*8, 'Q') == 0, 'Expected pre-signing input')
require(number(opt+112+5*8, 'Q') != 0, 'Missing relocations')
table = opt + number(pe+20, 'H')
end = 0
sections = []
for index in range(number(pe+6, 'H')):
    pos = table + index*40
    sections.append(data[pos:pos+8].rstrip(b'\0'))
    flags = number(pos+36)
    require(flags & 0xa0000000 != 0xa0000000, 'Writable executable section')
    end = max(end, number(pos+20) + number(pos+16))
require(sections == [b'.text', b'.rdata', b'.data', b'.reloc', b'.rsrc'], 'Unexpected sections')
require(end == len(data), 'Overlay or truncation detected')
headers = subprocess.check_output(['objdump', '-p', path], text=True)
dlls = re.findall(r'dll name: (\S+)', headers.lower())
require(sorted(dlls) == ['comdlg32.dll','gdi32.dll','kernel32.dll','user32.dll'], 'Unexpected DLLs')
version = (root/'native/version.txt').read_text().strip()
require(re.fullmatch(r'[0-9]{1,5}\.[0-9]{1,5}\.[0-9]{1,5}', version), 'Bad version')
require(path.name == 'NOVA_ENGINE_V'+version.replace('.','_')+'_Native_Editor.exe', 'Filename version mismatch')
require(('NOVA_ENGINE_V'+version.replace('.','_')+'.log').encode('utf-16-le') in data, 'Log version mismatch')
require(('NOVA ENGINE V'+version).encode('utf-16-le') in data, 'Editor version mismatch')
require('createprocessw' not in headers.lower() and b'WinHttpOpen' in data and b'BCryptHashData' in data, 'Native updater missing or child process imported')
require('raw.githubusercontent.com'.encode('utf-16-le') in data and '/adamboukouri15-oss/NOVA-ENGINE/update-feed/dev-latest.txt'.encode('utf-16-le') in data, 'Native feed changed')
require(':Zone.Identifier'.encode('utf-16-le') in data, 'Internet zone handling missing')
require('WindowsPowerShell'.encode('utf-16-le') not in data and '-EncodedCommand'.encode('utf-16-le') not in data, 'Legacy updater embedded')
print(hashlib.sha256(data).hexdigest(), path.name, sep='  ')
