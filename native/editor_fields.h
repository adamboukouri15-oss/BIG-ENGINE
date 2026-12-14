#pragma once
#include "assets.h"
inline bool editField(Object &o, unsigned field, const char *text) {
  if (field >= 7)
    return false;
  const char *end = text;
  while (*end)
    end++;
  Token t{text, end};
  float v;
  if (!t.number(v))
    return false;
  t.spaces();
  if (t.p != end)
    return false;
  if (field >= 4 ? !(v >= .1f && v <= 30)
                 : !finiteRange(v, field == 3 ? 36000 : 1000))
    return false;
  float *values[] = {&o.x, &o.y, &o.z, &o.angle, &o.sx, &o.sy, &o.sz};
  *values[field] = v;
  return true;
}
