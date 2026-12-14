#pragma once
struct RasterPoint {
  float x, y, iz;
};
struct DepthSurface {
  unsigned *pixels;
  float *depth;
  int width, height;
  unsigned long long budget;
  // Reciprocal depth varies linearly in screen space. Clamp work before
  // processing overlapping, near-plane-spanning triangles from imported data.
  bool triangle(RasterPoint a, RasterPoint b, RasterPoint c, unsigned color) {
    float area = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
    if (area == 0)
      return true;
    auto smaller = [](float x, float y) { return x < y ? x : y; };
    auto larger = [](float x, float y) { return x > y ? x : y; };
    int x0 = int(larger(0, smaller(a.x, smaller(b.x, c.x))));
    int y0 = int(larger(0, smaller(a.y, smaller(b.y, c.y))));
    int x1 = int(smaller(float(width), larger(a.x, larger(b.x, c.x)) + 1));
    int y1 = int(smaller(float(height), larger(a.y, larger(b.y, c.y)) + 1));
    if (x0 >= x1 || y0 >= y1)
      return true;
    unsigned cost = (x1 - x0) * (y1 - y0);
    if (cost > budget)
      return false;
    budget -= cost;
    float r = 1 / area;
    float ux = (c.y - a.y) * r, uy = (a.x - c.x) * r, vx = (a.y - b.y) * r,
          vy = (b.x - a.x) * r;
    for (int y = y0; y < y1; ++y) {
      int index = y * width + x0;
      float u = (x0 + .5f - a.x) * ux + (y + .5f - a.y) * uy;
      float v = (x0 + .5f - a.x) * vx + (y + .5f - a.y) * vy;
      for (int x = x0; x < x1; ++x, ++index, u += ux, v += vx) {
        if (u < -.0001f || v < -.0001f || u + v > 1.0001f)
          continue;
        float d = a.iz + (b.iz - a.iz) * u + (c.iz - a.iz) * v;
        if (d > depth[index]) {
          depth[index] = d;
          pixels[index] = color;
        }
      }
    }
    return true;
  }
};
