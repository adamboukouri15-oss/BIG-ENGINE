#include "depth.h"
#include <cassert>
#include <cstdio>
int main() {
  unsigned pixels[100] = {};
  float z[100] = {};
  DepthSurface s{pixels, z, 10, 10, 1000};
  assert(s.triangle({0, 0, 1}, {10, 0, 1}, {0, 10, 1}, 15));
  assert(s.triangle({0, 0, .5f}, {0, 10, .5f}, {10, 0, .5f}, 55));
  assert(pixels[11] == 15 && pixels[99] == 0);
  assert(
      s.triangle({-30000, -30000, 3}, {30000, -30000, 3}, {0, 30000, 3}, 101));
  for (int i = 0; i < 100; i++)
    assert(pixels[i] == 101);
  s.budget = 2;
  assert(!s.triangle({0, 0, 4}, {0, 8, 4}, {8, 0, 4}, 77));
  puts("Depth occlusion, clipping and raster work bounds passed");
}
