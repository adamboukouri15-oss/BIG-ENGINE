#pragma once
#include "assets.h"
#include "import_gltf_geometry.h"
static bool importMeshFile(P path) {
  static unsigned char data[novaGltf::maxFile];
  static novaGltf::Importer gltf;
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
  bool parsed=isObj?parseObj(m,reinterpret_cast<const char*>(data),size,name):
    (isGltf||isGlb)&&gltf.parse(m,data,size,name);
  if (!parsed || meshCost(scene, assets) + m.triangles > MeshBudget)
    return false;
  unsigned kind = assets.count + 2;
  ++assets.count;
  history.record(scene);
  if(!instantiate(scene,assets,kind)){--assets.count;return false;}
  trace(isObj?"OBJ imported\r\n":"glTF geometry imported\r\n");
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
  o.filter = L"3D Meshes (*.obj;*.glb;*.gltf)\0*.obj;*.glb;*.gltf\0Wavefront OBJ\0*.obj\0Binary glTF\0*.glb\0Embedded glTF\0*.gltf\0";
  o.flags = 0x80000 | 0x1000 | 0x800 | 8;
  if (!GetOpenFileNameW(&o))
    return false;
  L before = stamp();
  if (scene.count == 128 || !importMeshFile(path)) {
    MessageBoxW(wnd,
                L"Import failed. Use OBJ (1 MiB) or glTF 2.0 GLB/embedded glTF (2 MiB), "
                L"one mesh with triangle primitives. Maximum 1024 vertices, 2048 triangles per mesh, "
                L"8 meshes, 8192 mesh triangles and 128 objects. External BIN, compression and sparse data unsupported.",
                L"NOVA ENGINE | Import", 0x10);
    trace("Mesh import rejected\r\n");
    return false;
  }
  lastImportTicks = stamp() - before;
  return true;
}
