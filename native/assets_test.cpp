#include "mesh_project.h"
#include <cassert>
#include <cstdio>
#include <cstring>
static Library lib{}, restored{};
static MeshProject package{};
int main() {
  auto parse = [](const char *s) {
    return parseObj(lib.meshes[0], s, unsigned(strlen(s)), L"roof.obj");
  };
  assert(!parse("v nan 1 0"));
  assert(!parse("v 1e999 0 0"));
  assert(!parse("v 1 0 0\nf -2 2 1"));
  assert(!parse("v 1 0 0\nv 0 1 0\nv 0 0 1\nf 0 1 2"));
  assert(!parse("v 1 0 0\nv 0 1 0\nv 0 0 1\nf 1 2 3/"));
  assert(parse("# unit\r\nv 0 0 0\nv 2e0 0 0\nv 2 1 0\nv 0 1 0\nf -4//1 -3/2/1 "
               "-2 -1 # face"));
  auto &m = lib.meshes[0];
  assert(m.triangles == 2 && m.extent.y == 1 && m.extent.z == .1f);
  lib.count = 2;
  lib.meshes[1] = m;
  Scene s{};
  demo(s);
  assert(package.pack(s, lib) && package.bytes() == 6668);
  assert(instantiate(s, lib, 3) && instantiate(s, lib, 3));
  assert(!valid(s) && package.pack(s, lib) && package.count == 1 &&
         package.scene.obj[3].kind == 2);
  assert(package.unpack(package.bytes(), restored) && restored.count == 1);
  assert(!package.unpack(package.bytes() - 1, restored));
  package.meshes[0].faces[1].index[0] = 60000;
  assert(!package.unpack(package.bytes(), restored) &&
         restored.meshes[0].faces[1].index[0] == 0);
  assert(!package.unpack(6668, restored));
  lib.meshes[1].triangles = MaxTriangles;
  assert(instantiate(s, lib, 3) && instantiate(s, lib, 3) &&
         !instantiate(s, lib, 3));
  puts("OBJ normalization, references, mesh budget, legacy and corrupt "
       "projects passed");
}
