#pragma once
#include "assets.h"
#include "scene_store.h"

// Only referenced assets travel with a project. Remap a copy, never the live
// undo state.
struct MeshProject {
  Scene scene;
  unsigned format, count;
  Mesh meshes[MaxMeshes];
  unsigned bytes() const {
    return count ? sizeof(Scene) + 8 + count * sizeof(Mesh) : sizeof(Scene);
  }
  bool pack(const Scene &s, const Library &lib) {
    if (lib.count > MaxMeshes || !valid(s, 1 + lib.count) ||
        meshCost(s, lib) > MeshBudget)
      return false;
    scene = s;
    for (unsigned i = s.count; i < 128; i++)
      scene.obj[i] = {};
    format = 0x314d4742;
    count = 0;
    unsigned ids[MaxMeshes] = {};
    for (unsigned i = 0; i < s.count; i++) {
      auto &id = scene.obj[i].kind;
      if (id < 2)
        continue;
      unsigned k = id - 2;
      if (!ids[k]) {
        auto &m = lib.meshes[k];
        if (!validMesh(m))
          return false;
        ids[k] = count + 2;
        meshes[count++] = m;
      }
      id = ids[k];
    }
    return true;
  }
  bool unpack(unsigned length, Library &lib) {
    if (length == sizeof(Scene))
      count = 0;
    else if (length < sizeof(Scene) + 8 || format != 0x314d4742 || !count ||
             count > MaxMeshes || length != bytes())
      return false;
    if (!valid(scene, 1 + count))
      return false;
    unsigned cost = 0;
    for (unsigned i = 0; i < count; i++)
      if (!validMesh(meshes[i]))
        return false;
    for (unsigned i = 0; i < scene.count; i++) {
      unsigned kind = scene.obj[i].kind;
      if (kind >= 2)
        cost += meshes[kind - 2].triangles;
    }
    if (cost > MeshBudget)
      return false;
    lib.count = count;
    for (unsigned i = 0; i < count; i++)
      lib.meshes[i] = meshes[i];
    return true;
  }
};
static_assert(sizeof(MeshProject) ==
                  sizeof(Scene) + 8 + MaxMeshes * sizeof(Mesh),
              "Disk layout");
