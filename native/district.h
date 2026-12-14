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
  gameObject(s, 0, 3.1f, -5, 4, .55f, .6f, .47f, .33f, .93f);
  for (int side = -1; side <= 1; side += 2)
    gameObject(s, side * 1.92f, 1.52f, -5, .15f, 2.8f, .26f, .32f, .35f, .55f);
  // Frontages, corner lamps and rooftop trim share the regular edit tools.
  for (int side = -1; side <= 1; side += 2) {
    float x = side * 5.3f;
    for (int i = 0; i < 3; i++) {
      float h = 2.5f + float((i + side + 2) % 3) * 1.6f;
      float z = float(4 * i - 5);
      float cornice = .31f + h * 1.1f / 1.7f;
      gameObject(s, x, cornice, z, 3.86f, .12f, 3.2f, .24f, .25f, .44f);
      gameObject(s, x + .9f, 1.0f, z + 1.58f, .88f, 1.38f, .14f, .14f, .23f,
                 .36f);
      gameObject(s, x - .75f, 1.13f, z + 1.58f, 1.44f, .76f, .12f, 1, .74f,
                 .42f);
      gameObject(s, x, 1.74f, z + 1.86f, 3.58f, .15f, .78f, side < 0 ? .23f : 1,
                 .55f, side < 0 ? .91f : .32f);
      if (h > 3)
        gameObject(s, x, 2.38f, z + 1.59f, 2.79f, .52f, .13f, .27f, .79f, .95f);
      gameObject(s, x + 1.07f, .35f + h * .93f, z - .64f, .43f, h * .28f, .44f,
                 .23f, .28f, .42f);
    }
    for (float z = -3; z <= 5; z += 8) {
      gameObject(s, side * 2.45f, 1.77f, z, .12f, 3, .12f, .18f, .21f, .33f);
      gameObject(s, side * 2.15f, 3.31f, z, .72f, .12f, .17f, .24f, .29f, .43f);
      gameObject(s, side * 1.89f, 3.15f, z, .32f, .21f, .3f, 1, .86f, .46f);
    }
  }
  s.selected = 9;
  return true;
}
