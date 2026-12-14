#include "geometry.h"
#include <cassert>
#include <cstdio>
static Library assets;
int main() {
  Scene s{};
  s.magic = MAGIC;
  Camera c = makeCamera(800, 600, 0, 0, 12, 0, 0);
  for (int i = 0; i < 2; i++) {
    add(s, i);
    auto &o = s.obj[i];
    o.x = 0;
    o.y = .8f;
    o.z = i * 2.f;
  }
  assert(pickMesh(s, assets, c, 400, 300) == 1);
  assert(pickMesh(s, assets, c, 0, 0) == s.count);
  const char obj[] = "v -1 -1 0\nv 1 -1 0\nv 0 1 0\nf 1 2 3";
  assert(parseObj(assets.meshes[0], obj, sizeof(obj) - 1, L"triangle"));
  assets.count = 1;
  assert(instantiate(s, assets, 2));
  auto &o = s.obj[2];
  o.x = 0;
  o.y = .8f;
  o.z = 4;
  assert(pickMesh(s, assets, c, 400, 300) == 2);
  assert(pickMesh(s, assets, c, 449, 251) == s.count);
  o.z = 12.5f;
  assert(pickMesh(s, assets, c, 400, 300) == 1);
  puts("Nearest mesh picking, silhouette misses and behind-camera rejection "
       "passed");
}
