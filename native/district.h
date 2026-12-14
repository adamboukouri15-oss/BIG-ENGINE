#pragma once
#include "assets.h"
#include "depot_data.h"
#include "gameplay.h"

// Original modular street. Every window, curb and tree is a regular editable
// object.
inline bool district(Scene &s, Library &lib) {
  if (lib.count >= MaxMeshes)
    return false;
  unsigned kind = lib.count + 2;
  if (!parseObj(lib.meshes[lib.count], depot, sizeof(depot) - 1, L"Depot.obj"))
    return false;
  lib.count++;
  s.count = s.selected = 0;
  s.magic = MAGIC;
  gameObject(s, 0, .07f, 0, 17, .14f, 15, .14f, .16f, .23f);
  for (int i = -3; i <= 3; ++i)
    gameObject(s, 0, .16f, float(i * 2), .1f, .1f, 1, .98f, .76f, .34f);
  for (int side = -1; side <= 1; side += 2) {
    float x = side * 5.3f;
    gameObject(s, x, .19f, 0, 6, .22f, 15, .45f, .48f, .62f);
    for (int i = 0; i < 3; i++) {
      float z = float(4 * i - 5);
      float h = 2.5f + float((i + side + 2) % 3) * 1.6f;
      gameObject(s, x, .31f + h * .5f, z, 3.7f, h, 3.1f, .35f + i * .115f, .41f,
                 .68f, kind);
      for (int row = 0; row < (i + side + 2) % 3 + 1; ++row)
        for (int j = -1; j <= 1; ++j)
          gameObject(s, x - side * 1.87f, .94f + row * .95f, z + j * .85f, .12f,
                     .47f, .54f, 1, .69f, .29f);
      gameObject(s, x - side * 2.5f, .91f, z + 1.35f, .18f, 1.24f, .18f, .42f,
                 .25f, .18f);
      gameObject(s, x - side * 2.5f, 1.97f, z + 1.35f, 1.12f, 2, 1.1f, .2f,
                 .75f, .54f, 1);
    }
    gameObject(s, x, .67f, 6, 2, .16f, .68f, .82f, .42f, .24f);
    for (int i = -1; i <= 1; i += 2)
      gameObject(s, x + i * .72f, .47f, 6, .15f, .36f, .6f, .27f, .32f, .4f);
  }
  gameObject(s, 0, 1.7f, -5, 4, .55f, .6f, .47f, .33f, .93f);
  s.selected = 9;
  return true;
}
