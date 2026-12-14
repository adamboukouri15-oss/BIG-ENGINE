#pragma once
#include "assets.h"
static bool importObjFile(P path) {
  static char data[ObjBytes];
  if (assets.count >= MaxMeshes)
    return false;
  H f = CreateFileW(path, 0x80000000, 1, nullptr, 3, 0x80, nullptr);
  if (f == (H)(L)-1)
    return false;
  D high = 0, size = GetFileSize(f, &high), n = 0;
  bool ok = !high && size && size <= ObjBytes &&
            ReadFile(f, data, size, &n, nullptr) && n == size;
  if (!CloseHandle(f) || !ok)
    return false;
  P name = path;
  for (P p = path; *p; p++)
    if (*p == '/' || *p == 92)
      name = p + 1;
  Mesh &m = assets.meshes[assets.count];
  memset(&m, 0, sizeof m);
  if (!parseObj(m, data, size, name) ||
      meshCost(scene, assets) + m.triangles > MeshBudget)
    return false;
  unsigned kind = assets.count + 2;
  ++assets.count;
  history.record(scene);
  instantiate(scene, assets, kind);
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
  o.filter = L"Wavefront OBJ (*.obj)\0*.obj\0";
  o.flags = 0x80000 | 0x1000 | 0x800 | 8;
  if (!GetOpenFileNameW(&o))
    return false;
  L before = stamp();
  if (scene.count == 128 || !importObjFile(path)) {
    MessageBoxW(wnd,
                L"Import failed. Use a valid geometry OBJ up to 1 MiB, 1024 "
                L"vertices and 2048 triangles. Maximum 8 meshes, 8192 mesh "
                L"triangles and 128 objects per scene.",
                L"NOVA ENGINE | Import", 0x10);
    trace("OBJ import rejected\r\n");
    return false;
  }
  lastImportTicks = stamp() - before;
  trace("OBJ imported\r\n");
  return true;
}
