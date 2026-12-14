"""Generate original triangle fixtures; no network assets."""
import base64, json, pathlib, struct, sys
out=pathlib.Path(sys.argv[1]);out.mkdir(parents=True,exist_ok=True)
binary=struct.pack('<9f3H',0,0,0,1,0,0,0,1,0,0,1,2)
doc={"asset":{"version":"2.0"},"buffers":[{"byteLength":len(binary)}],
"bufferViews":[{"buffer":0,"byteLength":36},{"buffer":0,"byteOffset":36,"byteLength":6}],
"accessors":[{"bufferView":0,"componentType":5126,"count":3,"type":"VEC3","min":[0,0,0],"max":[1,1,0]},{"bufferView":1,"componentType":5123,"count":3,"type":"SCALAR"}],
"meshes":[{"primitives":[{"attributes":{"POSITION":0},"indices":1}]}],"nodes":[{"mesh":0}],"scenes":[{"nodes":[0]}],"scene":0}
j=json.dumps(doc,separators=(',',':')).encode()
j+=b' '*(-len(j)%4)
p=binary+b'\0'*(-len(binary)%4)
(out/'triangle.glb').write_bytes(struct.pack('<III',0x46546c67,2,28+len(j)+len(p))+struct.pack('<II',len(j),0x4e4f534a)+j+struct.pack('<II',len(p),0x004e4942)+p)
doc['buffers'][0]['uri']='data:application/octet-stream;base64,'+base64.b64encode(binary).decode()
(out/'triangle.gltf').write_text(json.dumps(doc),encoding='ascii')

(out/'triangle.bin').write_bytes(binary)
doc['buffers'][0]['uri']='triangle.bin'
(out/'external.gltf').write_text(json.dumps(doc),encoding='ascii')
