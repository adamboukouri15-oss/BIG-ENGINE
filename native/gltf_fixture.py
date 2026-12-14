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

# Original bounded two-joint animation fixture.
rigbin=struct.pack('<16f',0,2,0,0,0,2,0,0,0,0,0,1,0,0,1,0)
rigdoc={"asset":{"version":"2.0"},"buffers":[{"byteLength":64}],
"bufferViews":[{"buffer":0,"byteLength":8},{"buffer":0,"byteOffset":8,"byteLength":24},{"buffer":0,"byteOffset":32,"byteLength":32}],
"accessors":[{"bufferView":0,"componentType":5126,"count":2,"type":"SCALAR","min":[0],"max":[2]},{"bufferView":1,"componentType":5126,"count":2,"type":"VEC3"},{"bufferView":2,"componentType":5126,"count":2,"type":"VEC4"}],
"nodes":[{"children":[1]},{"translation":[0,1,0]}],"skins":[{"joints":[1,0]}],"scenes":[{"nodes":[0]}],"scene":0,
"animations":[{"samplers":[{"input":0,"output":1},{"input":0,"output":2}],"channels":[{"sampler":0,"target":{"node":0,"path":"translation"}},{"sampler":1,"target":{"node":0,"path":"rotation"}}]}]}
j=json.dumps(rigdoc,separators=(',',':')).encode()
j+=b' '*(-len(j)%4)
(out/'rig.glb').write_bytes(struct.pack('<III',0x46546c67,2,28+len(j)+len(rigbin))+struct.pack('<II',len(j),0x4e4f534a)+j+struct.pack('<II',len(rigbin),0x004e4942)+rigbin)
