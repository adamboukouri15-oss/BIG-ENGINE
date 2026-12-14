#pragma once
#include "assets.h"
#include "lighting.h"
template <class Visitor>
inline void visitFaces(const Object &o, const Library &assets, Visitor emit) {
  if (o.kind >= 2) {
    const auto &m = assets.meshes[o.kind - 2];
    for (unsigned i = 0; i < m.triangles; i++) {
      Vec world[3];
      for (int j = 0; j < 3; j++) {
        world[j] = objectPoint(o, m.points[m.faces[i].index[j]]);
      }
      emit(world, 3);
    }
    return;
  }
  Vec v[8];
  if (o.kind == 0) {
    const Vec box[8] = {{-.5f, -.5f, -.5f}, {.5f, -.5f, -.5f}, {.5f, .5f, -.5f},
                        {-.5f, .5f, -.5f},  {-.5f, -.5f, .5f}, {.5f, -.5f, .5f},
                        {.5f, .5f, .5f},    {-.5f, .5f, .5f}};
    const int idx[6][4] = {{0, 1, 2, 3}, {4, 7, 6, 5}, {0, 4, 5, 1},
                           {3, 2, 6, 7}, {0, 3, 7, 4}, {1, 5, 6, 2}};
    for (int j = 0; j < 8; j++)
      v[j] = objectPoint(o, box[j]);
    for (int j = 0; j < 6; j++) {
      Vec world[4];
      for (int k = 0; k < 4; k++) {
        world[k] = v[idx[j][k]];
      }
      emit(world, 4);
    }
  } else {
    const Vec dia[6] = {{.5f, 0, 0},  {0, 0, .5f}, {-.5f, 0, 0},
                        {0, 0, -.5f}, {0, .5f, 0}, {0, -.5f, 0}};
    for (int j = 0; j < 6; j++)
      v[j] = objectPoint(o, dia[j]);
    for (int j = 0; j < 4; j++) {
      Vec a[3] = {v[4], v[j], v[(j + 1) % 4]},
          b[3] = {v[5], v[(j + 1) % 4], v[j]};
      emit(a, 3);
      emit(b, 3);
    }
  }
}

// Double-sided camera-space ray. Parameter t is camera depth, including near
// clipping.
inline float hitDepth(Vec ray, Vec a, Vec b, Vec c) {
  Vec e1 = sub3(b, a), e2 = sub3(c, a), h = cross3(ray, e2),
      s = {-a.x, -a.y, -a.z};
  float det = dot3(e1, h);
  if (ab(det) < 1e-8f)
    return 0;
  float u = dot3(s, h) / det;
  if (u < 0 || u > 1)
    return 0;
  Vec q = cross3(s, e1);
  float v = dot3(ray, q) / det;
  if (v < 0 || u + v > 1)
    return 0;
  float depth = dot3(e2, q) / det;
  return depth >= .1f ? depth : 0;
}
inline unsigned pickMesh(const Scene &scene, const Library &assets,
                         const Camera &c, float x, float y) {
  if (c.focal <= 0)
    return scene.count;
  Vec ray = {(x - c.halfW) / c.focal, (c.halfH - y) / c.focal, 1};
  float best = 1e20f;
  unsigned found = scene.count;
  for (unsigned i = 0; i < scene.count; ++i) {
    const auto &o = scene.obj[i];
    if (outsideView(c, o))
      continue;
    visitFaces(o, assets, [&](const Vec *world, int count) {
      Vec p[4];
      for (int j = 0; j < count; ++j)
        p[j] = cameraPoint(c, world[j]);
      for (int j = 2; j < count; ++j) {
        float t = hitDepth(ray, p[0], p[j - 1], p[j]);
        if (t && t < best) {
          best = t;
          found = i;
        }
      }
    });
  }
  return found;
}
