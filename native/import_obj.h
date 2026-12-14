#pragma once
#include "assets.h"
#include "import_gltf_geometry.h"
// Global zero-initialized importer avoids CRT thread-safe local-static guards.
static novaGltf::Importer gltf;
static bool adjacentBin(const char* name,unsigned char* data,unsigned size,void* context){
  P source=static_cast<P>(context);
  unsigned dir=0;
  for(unsigned i=0;source[i];i++)if(source[i]=='/'||source[i]==92)dir=i+1;
  wchar_t path[1024]={};
  if(dir>=896)return false;
  for(unsigned i=0;i<dir;i++)path[i]=source[i];
  unsigned n=dir;for(unsigned i=0;name[i];i++){if(n>=1023)return false;path[n++]=wchar_t(name[i]);}
  H f=CreateFileW(path,0x80000000,1,nullptr,3,0x80|0x00200000,nullptr);
  if(f==(H)(L)-1)return false;
  D high=0,read=0;
  bool ok=GetFileSize(f,&high)==size&&!high&&ReadFile(f,data,size,&read,nullptr)&&read==size;
  return CloseHandle(f)&&ok;
}
static bool importMeshFile(P path) {
  static unsigned char data[novaGltf::maxFile];
  if (assets.count >= MaxMeshes)
    return false;
  H f = CreateFileW(path, 0x80000000, 1, nullptr, 3, 0x80, nullptr);
  if (f == (H)(L)-1)
    return false;
  D high = 0, size = GetFileSize(f, &high), n = 0;
  bool ok = !high && size && size <= sizeof(data) &&
            ReadFile(f, data, size, &n, nullptr) && n == size;
  if (!CloseHandle(f) || !ok)
    return false;
  P name = path;
  for (P p = path; *p; p++)
    if (*p == '/' || *p == 92)
      name = p + 1;
  Mesh &m = assets.meshes[assets.count];
  memset(&m, 0, sizeof m);
  P ext=name;
  for(P p=name;*p;p++)if(*p==L'.')ext=p;
  auto suffix=[&](P wanted){P p=ext;while(*p&&*wanted&&lowerAscii(*p)==*wanted){p++;wanted++;}return !*p&&!*wanted;};
  bool isObj=suffix(L".obj"),isGltf=suffix(L".gltf"),isGlb=suffix(L".glb");
  gltf.reduced=false;
  bool parsed=isObj?parseObj(m,reinterpret_cast<const char*>(data),size,name):
    (isGltf||isGlb)&&gltf.parse(m,data,size,name,isGltf?adjacentBin:nullptr,const_cast<wchar_t*>(path));
  if (!parsed || meshCost(scene, assets) + m.triangles > MeshBudget)
    return false;
  unsigned kind = assets.count + 2;
  ++assets.count;
  history.record(scene);
  if(!instantiate(scene,assets,kind)){--assets.count;return false;}
  trace(isObj?"OBJ imported\r\n":"glTF geometry imported\r\n");
  if(gltf.reduced)trace("glTF static auto LOD imported\r\n");
  auto &o = scene.obj[scene.selected];
  o.x = panx;
  o.z = panz;
  dirty = true;
  return true;
}
static L lastImportTicks;
static L stamp();
static bool importDialog() {
  static wchar_t path[1024];
  path[0] = 0;
  OFN o = {};
  o.size = sizeof(o);
  o.owner = wnd;
  o.file = path;
  o.maxFile = 1024;
  o.filter = L"3D Meshes (*.obj;*.glb;*.gltf)\0*.obj;*.glb;*.gltf\0Wavefront OBJ\0*.obj\0Binary glTF\0*.glb\0glTF\0*.gltf\0";
  o.flags = 0x80000 | 0x1000 | 0x800 | 8;
  if (!GetOpenFileNameW(&o))
    return false;
  L before = stamp();
  if (scene.count == 128 || !importMeshFile(path)) {
    MessageBoxW(wnd,
                L"Import failed. Use OBJ (1 MiB) or glTF 2.0 GLB/glTF (8 MiB), "
                L"one mesh with triangle primitives. Maximum 1024 vertices, 2048 triangles per mesh, "
                L"8 meshes, 8192 mesh triangles and 128 objects. Single static identity-node meshes may use automatic LOD. One BIN buffer up to 4 MiB; compression and sparse data unsupported.",
                L"NOVA ENGINE | Import", 0x10);
    trace("Mesh import rejected\r\n");
    return false;
  }
  lastImportTicks = stamp() - before;
  if(gltf.reduced)MessageBoxW(wnd,L"Static model imported with automatic low-poly LOD (up to 1024 vertices / 2048 triangles). Original file unchanged. Textures, rig and animation are not imported.",L"NOVA ENGINE | Auto LOD",0x40);
  return true;
}
