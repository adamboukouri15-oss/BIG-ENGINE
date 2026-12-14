#pragma once
#include "depth.h"
struct BitmapHeader {
  D size;
  I width, height;
  unsigned short planes, bits;
  D compression, bytes;
  I mx, my;
  D colors, important;
};
static_assert(sizeof(BitmapHeader) == 40);
DLL H CreateDIBSection(H, const BitmapHeader *, U, void **, H, D);
DLL B GdiFlush();
struct ViewSurface {
  H dc, bmp, old;
  unsigned *pixels;
  int width, height;
  void release() {
    if (old)
      SelectObject(dc, old);
    if (bmp)
      DeleteObject(bmp);
    if (dc)
      DeleteDC(dc);
    *this = {};
  }
  bool resize(H target, int w, int h) {
    if (old && w == width && h == height)
      return true;
    release();
    if (w < 1 || h < 1 || W(w) * h > 2400000)
      return false;
    BitmapHeader header = {sizeof(BitmapHeader), w, -h, 1, 32};
    dc = CreateCompatibleDC(target);
    void *raw = nullptr;
    bmp = dc ? CreateDIBSection(target, &header, 0, &raw, nullptr, 0) : nullptr;
    if (bmp && raw)
      old = SelectObject(dc, bmp);
    if (!old) {
      release();
      return false;
    }
    pixels = static_cast<unsigned *>(raw);
    width = w;
    height = h;
    return true;
  }
  bool render() {
    static float depth[2400000];
    if (!GdiFlush())
      return false;
    memset(depth, 0, width * height * sizeof(float));
    DepthSurface raster{pixels, depth, width, height, 24000000};
    for (int i = 0; i < faceCount; i++) {
      auto &f = faces[i];
      unsigned col =
          ((f.color & 255) << 16) | (f.color & 0xff00) | (f.color >> 16);
      if (f.selected)
        col = ((col >> 1) & 0x7f7f7f) + 0x23307f;
      for (int j = 2; j < f.n; j++)
        if (!raster.triangle(f.screen[0], f.screen[j - 1], f.screen[j], col))
          return false;
    }
    return true;
  }
};
static ViewSurface surface;
static bool depthUsed = false;
