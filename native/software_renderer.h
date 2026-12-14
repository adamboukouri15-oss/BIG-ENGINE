#pragma once
struct Face {
  Point p[6];
  int n;
  float z;
  D color;
  bool selected;
};
static Face faces[(128 * 8 + MeshBudget)];
static int faceCount;
static D rgb(float r, float g, float b) {
  return (D)(clamp01(r) * 255) | ((D)(clamp01(g) * 255) << 8) |
         ((D)(clamp01(b) * 255) << 16);
}
static void line(H h, const Camera &c, Vec a, Vec b, D color) {
  Screen q, r;
  Vec av = cameraPoint(c, a), bv = cameraPoint(c, b);
  if (!clipSegment(av, bv) || !project(c, av, q) || !project(c, bv, r))
    return;
  SetDCPenColor(h, color);
  MoveToEx(h, q.x, q.y, nullptr);
  LineTo(h, r.x, r.y);
}
static void addFace(const Camera &c, const Vec *p, int n, D color,
                    bool selected) {
  Vec clipped[6];
  int cnt = clipPolygon(p, n, clipped);
  if (cnt < 3 || faceCount >= (128 * 8 + MeshBudget))
    return;
  Face &f = faces[faceCount];
  f.n = cnt;
  f.z = 0;
  f.color = color;
  f.selected = selected;
  for (int j = 0; j < cnt; j++) {
    Screen q;
    if (!project(c, clipped[j], q))
      return;
    f.p[j] = {q.x, q.y};
    f.z += clipped[j].z;
  }
  f.z /= cnt;
  faceCount++;
}
static void shadow(H h, const Camera &c, const Object &o, Light l) {
  if (o.y + o.sy * .5f <= 0)
    return;
  Vec v[4];
  const Vec base[4] = {
      {-.5f, .5f, -.5f}, {.5f, .5f, -.5f}, {.5f, .5f, .5f}, {-.5f, .5f, .5f}};
  for (int i = 0; i < 4; i++)
    v[i] = cameraPoint(c, groundShadow(objectPoint(o, base[i]), l));
  Vec clipped[6];
  int n = clipPolygon(v, 4, clipped);
  if (n < 3)
    return;
  Point p[6];
  for (int i = 0; i < n; i++) {
    Screen q;
    if (!project(c, clipped[i], q))
      return;
    p[i] = {q.x, q.y};
  }
  D shade = rgb(.065f, .09f, .12f);
  SetDCBrushColor(h, shade);
  SetDCPenColor(h, shade);
  Polygon(h, p, n);
}

static void submit(const Camera &c, const Object &o, Light sun, bool sel) {
  if (o.kind >= 2) {
    const auto &m = assets.meshes[o.kind - 2];
    for (U i = 0; i < m.triangles; i++) {
      Vec a[3], world[3];
      for (int j = 0; j < 3; j++) {
        world[j] = objectPoint(o, m.points[m.faces[i].index[j]]);
        a[j] = cameraPoint(c, world[j]);
      }
      Vec col = faceLight(o, world, 3, sun);
      addFace(c, a, 3, rgb(col.x, col.y, col.z), sel);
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
      Vec a[4], world[4];
      for (int k = 0; k < 4; k++) {
        world[k] = v[idx[j][k]];
        a[k] = cameraPoint(c, world[k]);
      }
      Vec color = faceLight(o, world, 4, sun);
      addFace(c, a, 4, rgb(color.x, color.y, color.z), sel);
    }
  } else {
    const Vec dia[6] = {{.5f, 0, 0},  {0, 0, .5f}, {-.5f, 0, 0},
                        {0, 0, -.5f}, {0, .5f, 0}, {0, -.5f, 0}};
    for (int j = 0; j < 6; j++)
      v[j] = objectPoint(o, dia[j]);
    for (int j = 0; j < 4; j++) {
      Vec a[3] = {v[4], v[j], v[(j + 1) % 4]},
          b[3] = {v[5], v[(j + 1) % 4], v[j]};
      Vec ca = faceLight(o, a, 3, sun), cb = faceLight(o, b, 3, sun);
      for (int k = 0; k < 3; k++) {
        a[k] = cameraPoint(c, a[k]);
        b[k] = cameraPoint(c, b[k]);
      }
      addFace(c, a, 3, rgb(ca.x, ca.y, ca.z), sel);
      addFace(c, b, 3, rgb(cb.x, cb.y, cb.z), sel);
    }
  }
}

static void flushFaces(H hdc, bool wireMode) {
  // Stable back-to-front merge sort. Only move indices.
  static int indices[MeshBudget + 1024], scratch[MeshBudget + 1024];
  int *order = indices, *tmp = scratch;
  for (int i = 0; i < faceCount; i++)
    order[i] = i;
  for (int stride = 1; stride < faceCount; stride *= 2) {
    for (int base = 0; base < faceCount; base += 2 * stride) {
      int mid = base + stride, limit = mid + stride;
      if (limit > faceCount)
        limit = faceCount;
      if (mid > limit)
        mid = limit;
      int a = base, b = mid;
      for (int j = base; j < limit; j++)
        tmp[j] =
            (b >= limit || (a < mid && faces[order[a]].z >= faces[order[b]].z))
                ? order[a++]
                : order[b++];
    }
    int *swap = order;
    order = tmp;
    tmp = swap;
  }
  for (int i = 0; i < faceCount; i++) {
    Face &f = faces[order[i]];
    if (wireMode)
      SelectObject(hdc, GetStockObject(5));
    else
      SetDCBrushColor(hdc, f.color);
    SetDCPenColor(hdc, f.selected ? rgb(.55f, .82f, 1)
                       : wireMode ? rgb(.60f, .67f, .74f)
                                  : f.color);
    Polygon(hdc, f.p, f.n);
  }
}
static unsigned visibleFaces = 0;
static void draw(H target, int w, int h) {
  if (!ready || w < 1 || h < 1)
    return;
  H hdc = target;
  H oldBrush = SelectObject(hdc, GetStockObject(18)),
    oldPen = SelectObject(hdc, GetStockObject(19));
  Rect rect = {0, 0, w, h};
  SetDCBrushColor(hdc, rgb(.11f, .15f, .20f));
  FillRect(hdc, &rect, GetStockObject(18));
  Camera c = makeCamera(w, h, yaw, pitch, zoom, panx, panz);
  Light sun = lightPreset(lightMode);
  if (showGrid && (!play || game.active))
    for (int i = -20; i <= 20; i++) {
      line(hdc, c, {float(i), 0, -20}, {float(i), 0, 20},
           i ? rgb(.24f, .30f, .35f) : rgb(.66f, .26f, .25f));
      line(hdc, c, {-20, 0, float(i)}, {20, 0, float(i)},
           i ? rgb(.24f, .30f, .35f) : rgb(.25f, .39f, .70f));
    }
  if (showShadows)
    for (U i = 0; i < scene.count; i++)
      shadow(hdc, c, scene.obj[i], sun);
  faceCount = 0;
  for (U i = 0; i < scene.count; i++) {
    const Object &o = scene.obj[i];
    if (outsideView(c, o))
      continue;
    bool sel = !play && i == scene.selected;
    submit(c, o, sun, sel);
  }
  visibleFaces = faceCount;
  flushFaces(hdc, wireMode);
  if (oldBrush)
    SelectObject(hdc, oldBrush);
  if (oldPen)
    SelectObject(hdc, oldPen);
}

static void preview(H d, Region r, Object o) {
  int state = SaveDC(d);
  if (!state)
    return;
  IntersectClipRect(d, r.x, r.y, r.x + r.w, r.y + r.h);
  SetViewportOrgEx(d, r.x, r.y, nullptr);
  SelectObject(d, GetStockObject(18));
  SelectObject(d, GetStockObject(19));
  Camera c = makeCamera(r.w, r.h, 32, 23, 2.95f, 0, 0);
  o.x = o.z = 0;
  o.y = .83f;
  faceCount = 0;
  submit(c, o, lightPreset(0), false);
  flushFaces(d, false);
  RestoreDC(d, state);
}
