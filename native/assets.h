#pragma once
#include "render_math.h"

constexpr unsigned MaxMeshes = 8, MaxVertices = 1024, MaxTriangles = 2048;
constexpr unsigned ObjBytes = 1024 * 1024, MeshBudget = 8192;
struct Triangle {
  unsigned short index[3];
};
struct Mesh {
  unsigned vertices, triangles;
  char name[44];
  Vec extent;
  Vec points[MaxVertices];
  Triangle faces[MaxTriangles];
};
struct Library {
  unsigned count;
  Mesh meshes[MaxMeshes];
};
static_assert(sizeof(Mesh) == 24640, "BGM1 disk layout");
inline bool validMesh(const Mesh &m) {
  if (!m.vertices || !m.triangles || m.vertices > MaxVertices ||
      m.triangles > MaxTriangles || !m.name[0] || m.name[43])
    return false;
  for (char c : m.name)
    if (c && (c < 32 || c > 126))
      return false;
  float lengths[] = {m.extent.x, m.extent.y, m.extent.z};
  for (float v : lengths)
    if (!(v >= .1f && v <= 30))
      return false;
  for (unsigned i = 0; i < m.vertices; i++) {
    auto v = m.points[i];
    if (!finiteRange(v.x, .501f) || !finiteRange(v.y, .501f) ||
        !finiteRange(v.z, .501f))
      return false;
  }
  for (unsigned i = 0; i < m.triangles; i++)
    for (auto j : m.faces[i].index)
      if (j >= m.vertices)
        return false;
  return true;
}
inline unsigned meshCost(const Scene &scene, const Library &lib) {
  unsigned sum = 0;
  for (unsigned i = 0; i < scene.count; i++) {
    unsigned id = scene.obj[i].kind;
    if (id >= 2) {
      if (id - 2 >= lib.count)
        return MeshBudget + 1;
      sum += lib.meshes[id - 2].triangles;
    }
  }
  return sum;
}
inline bool fits(const Scene &s, const Library &lib, unsigned kind) {
  return s.count < 128 &&
         (kind < 2 ||
          (kind - 2 < lib.count &&
           meshCost(s, lib) + lib.meshes[kind - 2].triangles <= MeshBudget));
}
inline bool instantiate(Scene &s, const Library &lib, unsigned kind) {
  if (!fits(s, lib, kind) || !add(s, kind))
    return false;
  if (kind >= 2) {
    auto &o = s.obj[s.selected];
    auto size = lib.meshes[kind - 2].extent;
    o.sx = size.x;
    o.sy = size.y;
    o.sz = size.z;
    o.y = o.sy * .5f;
    o.r = .57f;
    o.g = .63f;
    o.b = .89f;
  }
  return true;
}

// A cursor never reads beyond the caller's byte span, even on a truncated
// token.
struct Token {
  const char *p, *end;
  bool take(char c) {
    if (p == end || *p != c)
      return false;
    ++p;
    return true;
  }
  void spaces() {
    while (take(' ') || take('\t') || take('\r')) {
    }
  }
  bool done() {
    spaces();
    return p == end || *p == '#';
  }
  bool digit() { return p < end && *p >= '0' && *p <= '9'; }
  bool number(float &out) {
    spaces();
    bool neg = take('-');
    if (!neg)
      take('+');
    double value = 0, place = 1;
    bool seen = false;
    while (digit()) {
      seen = true;
      value = value * 10 + (*p++ - '0');
      if (value > 1e20)
        return false;
    }
    if (take('.'))
      while (digit()) {
        seen = true;
        place *= .1;
        value += place * (*p++ - '0');
      }
    if (!seen)
      return false;
    if (take('e') || take('E')) {
      bool down = take('-');
      if (!down)
        take('+');
      if (!digit())
        return false;
      int exp = 0;
      while (digit()) {
        exp = exp * 10 + (*p++ - '0');
        if (exp > 30)
          return false;
      }
      while (exp--)
        value *= down ? .1 : 10;
    }
    if (p != end && *p != ' ' && *p != '\t' && *p != '\r' && *p != '#')
      return false;
    out = float(neg ? -value : value);
    return finiteRange(out, 1000000);
  }
  bool index(int &value) {
    bool neg = take('-');
    if (!neg)
      take('+');
    int v = 0;
    while (digit()) {
      v = v * 10 + (*p++ - '0');
      if (v > 10000000)
        return false;
    }
    value = neg ? -v : v;
    return v != 0;
  }
};
inline bool parseObj(Mesh &m, const char *data, unsigned size,
                     const wchar_t *filename) {
  if (!size || size > ObjBytes)
    return false;
  for (unsigned i = 0; i < size; i++)
    if (!data[i])
      return false;
  m.vertices = m.triangles = 0;
  for (char &c : m.name)
    c = 0;
  for (unsigned i = 0; i < 43 && filename[i]; i++)
    m.name[i] =
        filename[i] >= 32 && filename[i] < 127 ? char(filename[i]) : '_';
  Vec lo{}, hi{};
  const char *end = data + size;
  while (data < end) {
    const char *start = data;
    while (data < end && *data != '\n')
      ++data;
    Token t{start, data};
    if (data < end)
      ++data;
    if (t.done())
      continue;
    char type = *t.p++;
    if (t.p == t.end || (*t.p != ' ' && *t.p != '\t')) {
      if (type == 'v' && t.p < t.end && (*t.p == 'n' || *t.p == 't'))
        continue;
      if (type == 'v' || type == 'f')
        return false;
      continue;
    }
    if (type == 'v') {
      Vec v{};
      if (m.vertices == MaxVertices || !t.number(v.x) || !t.number(v.y) ||
          !t.number(v.z))
        return false;
      if (!m.vertices)
        lo = hi = v;
      auto bounds = [](float a, float &low, float &high) {
        if (a < low)
          low = a;
        if (a > high)
          high = a;
      };
      bounds(v.x, lo.x, hi.x);
      bounds(v.y, lo.y, hi.y);
      bounds(v.z, lo.z, hi.z);
      m.points[m.vertices++] = v;
    } else if (type == 'f') {
      unsigned short first = 0, prev = 0;
      unsigned n = 0;
      while (!t.done()) {
        int id = 0, unused;
        if (!t.index(id))
          return false;
        id = id < 0 ? int(m.vertices) + id : id - 1;
        if (id < 0 || unsigned(id) >= m.vertices)
          return false;
        if (t.take('/')) {
          if (t.take('/')) {
            if (!t.index(unused))
              return false;
          } else if (!t.index(unused) || (t.take('/') && !t.index(unused)))
            return false;
        }
        if (t.p < t.end && *t.p != ' ' && *t.p != '\t' && *t.p != '\r' &&
            *t.p != '#')
          return false;
        if (!n)
          first = (unsigned short)id;
        if (n >= 2) {
          if (m.triangles == MaxTriangles || id == prev || id == first ||
              first == prev)
            return false;
          m.faces[m.triangles++] = {{first, prev, (unsigned short)id}};
        }
        prev = (unsigned short)id;
        ++n;
      }
      if (n < 3)
        return false;
    }
  }
  float x = hi.x - lo.x, y = hi.y - lo.y, z = hi.z - lo.z;
  float longest = x > y ? x : y;
  if (z > longest)
    longest = z;
  if (longest < .00001f)
    return false;
  auto scale = [&](float v) {
    float a = 2 * v / longest;
    return a < .1f ? .1f : a;
  };
  m.extent = {scale(x), scale(y), scale(z)};
  for (unsigned i = 0; i < m.vertices; i++) {
    Vec &p = m.points[i];
    p = {(p.x - lo.x - x * .5f) * 2 / longest / m.extent.x,
         (p.y - lo.y - y * .5f) * 2 / longest / m.extent.y,
         (p.z - lo.z - z * .5f) * 2 / longest / m.extent.z};
  }
  return validMesh(m);
}
