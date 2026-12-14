#pragma once
#include "core.h"
#include "ui_layout.h"
struct History {
  Scene undo[24], redo[24];
  unsigned nu = 0, nr = 0;
  void clear() { nu = nr = 0; }
  static void push(Scene *a, unsigned &n, const Scene &s) {
    if (n == 24) {
      for (unsigned i = 1; i < 24; i++)
        a[i - 1] = a[i];
      n = 23;
    }
    a[n++] = s;
  }
  void record(const Scene &s) {
    push(undo, nu, s);
    nr = 0;
  }
  bool back(Scene &s) {
    if (!nu)
      return false;
    push(redo, nr, s);
    s = undo[--nu];
    return true;
  }
  bool forward(Scene &s) {
    if (!nr)
      return false;
    push(undo, nu, s);
    s = redo[--nr];
    return true;
  }
};
inline void dragTransform(Object &o, const Object &start, unsigned mode,
                          unsigned axis, float amount, bool snap) {
  if (axis > 2 || !finiteRange(amount, 10000))
    return;
  if (snap) {
    float unit = mode == 1 ? .25f : mode == 2 ? 15.f : .1f;
    float q = amount / unit;
    amount = float(int(q + (q < 0 ? -.5f : .5f))) * unit;
  }
  if (mode == 1) {
    float *d[] = {&o.x, &o.y, &o.z};
    const float a[] = {start.x, start.y, start.z};
    *d[axis] = bounded(a[axis] + amount, -1000, 1000);
  } else if (mode == 2 && axis == 1) {
    o.angle = bounded(start.angle + amount, -36000, 36000);
  } else if (mode == 3) {
    float *d[] = {&o.sx, &o.sy, &o.sz};
    const float a[] = {start.sx, start.sy, start.sz};
    *d[axis] = bounded(a[axis] + amount, .1f, 30.f);
  }
}
inline bool duplicateObject(Scene &s) {
  if (!s.count || s.count >= 128)
    return false;
  Object o = s.obj[s.selected];
  o.x = bounded(o.x + .5f, -1000, 1000);
  o.vy = 0;
  s.selected = s.count;
  s.obj[s.count++] = o;
  return true;
}
