#pragma once
#include "depth.h"
#include "material_pbr.h"
struct Face {
  RasterPoint screen[6];
  Point p[6];
  int n;
  float z;
  D color;
  bool selected;
  Vec world[6], normal, albedo;
  unsigned material;
};
static constexpr unsigned FaceCapacity=novaGltf::StaticPreview::maxTriangles;
static_assert(FaceCapacity>=128*8+MeshBudget);
static Face faces[FaceCapacity];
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
                    bool selected, Vec normal, Vec albedo, unsigned material) {
  Vec clipped[6];
  int cnt = clipPolygon(p, n, clipped);
  if (cnt < 3 || faceCount >= int(FaceCapacity))
    return;
  Face &f = faces[faceCount];
  f.n = cnt;
  f.z = 0;
  f.color = color;
  f.selected = selected;
  f.normal = normal;
  f.albedo = albedo;
  f.material=material;
  for (int j = 0; j < cnt; j++) {
    Screen q;
    if (!project(c, clipped[j], q))
      return;
    f.p[j] = {q.x, q.y};
    float iz = 1 / clipped[j].z;
    float x = c.halfW + c.focal * clipped[j].x * iz;
    float y = c.halfH - c.focal * clipped[j].y * iz;
    f.screen[j] = {bounded(x, -30000, 30000), bounded(y, -30000, 30000), iz};
    f.world[j] = inverseCamera(c, clipped[j]);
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

#include "geometry.h"
static void submit(const Camera &c, const Object &o, Light sun, bool sel) {
  visitFaces(o, assets, [&](const Vec *world, int count) {
    Vec camera[4];
    for (int i = 0; i < count; ++i)
      camera[i] = cameraPoint(c, world[i]);
    Vec col = faceLight(o, world, count, sun);
    Vec normal = unit3(cross3(sub3(world[1],world[0]),sub3(world[2],world[0])));
    Vec center = {};
    for(int k=0;k<count;k++){center.x+=world[k].x/count;center.y+=world[k].y/count;center.z+=world[k].z/count;}
    if(dot3(normal,sub3(center,{o.x,o.y,o.z}))<0)normal={-normal.x,-normal.y,-normal.z};
    addFace(c, camera, count, rgb(col.x, col.y, col.z), sel, normal, {o.r,o.g,o.b}, o.material);
  });
}
static void submitSkin(const Camera& c,Light sun){
 if(!rigVisible||!skinVisible||game.active)return;
 static RigJoint posed[Skeleton::maxBones];
 static Vec world[DemoSkin::maxVertices];
 if(!demoRig.evaluate(posed,Skeleton::maxBones,{panx,1.08f,panz},0)||!demoSkin.deform(posed,demoRig.count,world,DemoSkin::maxVertices))return;
 // Same bounded face queue used by CPU depth and D3D11 rendering.
 Object tint={panx,1.08f,panz,1,1,1,.31f,.62f,.86f,0,0,0,0,1};
 int before=faceCount;
 for(unsigned i=0;i<demoSkin.faces;i++){
  Vec p[3],camera[3];
  for(unsigned k=0;k<3;k++){p[k]=world[demoSkin.face[i].index[k]];camera[k]=cameraPoint(c,p[k]);}
  Vec col=faceLight(tint,p,3,sun);
  Vec normal=unit3(cross3(sub3(p[1],p[0]),sub3(p[2],p[0])));
  addFace(c,camera,3,rgb(col.x,col.y,col.z),false,normal,{tint.r,tint.g,tint.b},1);
 }
 if(rigPreview&&faceCount>before){static bool logged=false;if(!logged){trace("Skinned mesh submitted during preview\r\n");logged=true;}}
}
static void submitImportedSkin(const Camera& c,Light sun){
 if(!importedVisible||game.active||!importedSkin.vertices)return;
 static RigJoint posed[novaGltf::ImportedRig::maxBones];
 static Vec world[MaxVertices];
 if(!importedClips.evaluate(posed,novaGltf::ImportedRig::maxBones)||!importedSkin.deform(posed,importedRig.bones,world,MaxVertices))return;
 Object tint={panx,1.08f,panz,1,1,1,.45f,.82f,.65f,0,0,0,0,1};
 int before=faceCount;
 for(unsigned i=0;i<importedSkin.triangles;i++){
  Vec p[3],camera[3];
  for(unsigned k=0;k<3;k++){p[k]=rigAdd(world[importedSkin.face[i].index[k]],{panx,1.08f,panz});camera[k]=cameraPoint(c,p[k]);}
  Vec col=faceLight(tint,p,3,sun);
  Vec normal=unit3(cross3(sub3(p[1],p[0]),sub3(p[2],p[0])));
  addFace(c,camera,3,rgb(col.x,col.y,col.z),false,normal,{tint.r,tint.g,tint.b},1);
 }
 if(importedPreview&&faceCount>before){static bool logged=false;if(!logged){trace("Imported skinned mesh submitted during preview\r\n");logged=true;}}
}
static void submitStaticPreview(const Camera&c,Light sun){
 Object tint={staticModelX,1,staticModelZ,1,1,1,.65f,.70f,.77f,0,0,0,0,1};
 int before=faceCount;
 for(unsigned i=0;i<staticModel.triangles;i++){
  Vec p[3],camera[3];
  for(unsigned k=0;k<3;k++){p[k]=staticModel.points[staticModel.faces[i].index[k]];p[k].x+=staticModelX;p[k].z+=staticModelZ;camera[k]=cameraPoint(c,p[k]);}
  Vec normal=unit3(cross3(sub3(p[1],p[0]),sub3(p[2],p[0])));
  float f=sun.ambient+sun.diffuse*clamp01(dot3(normal,sun.dir));
  Vec col={clamp01(tint.r*f*sun.tint.x),clamp01(tint.g*f*sun.tint.y),clamp01(tint.b*f*sun.tint.z)};
  addFace(c,camera,3,rgb(col.x,col.y,col.z),false,normal,{tint.r,tint.g,tint.b},1);
 }
 if(faceCount>before){static bool logged=false;if(!logged){trace("Full detail static preview submitted\r\n");logged=true;}}
}
static void flushFaces(H hdc, bool wireMode) {
  // Stable back-to-front merge sort. Only move indices.
  static int indices[FaceCapacity], scratch[FaceCapacity];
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
#include "depth_gdi.h"
#include "gpu_d3d11.h"
static unsigned visibleFaces = 0;
static void draw(H target, int w, int h) {
  if (!ready || w < 1 || h < 1)
    return;
  H hdc = !wireMode && surface.resize(target, w, h) ? surface.dc : target;
  H oldBrush = SelectObject(hdc, GetStockObject(18)),
    oldPen = SelectObject(hdc, GetStockObject(19));
  Rect rect = {0, 0, w, h};
  for (int i = 0; i < 64; i++) {
    float t = i / 63.f;
    SetDCBrushColor(hdc,
                    rgb(.095f + t * .17f, .12f + t * .17f, .24f + t * .16f));
    rect.top = i * h / 64;
    rect.bottom = (i + 1) * h / 64;
    FillRect(hdc, &rect, GetStockObject(18));
  }
  Camera c = makeCamera(w, h, yaw, pitch, zoom, panx, panz);
  Light sun = lightPreset(lightMode);
  if (showGrid && (!play || game.active))
    for (int i = -20; i <= 20; i++) {
      line(hdc, c, {float(i), 0, -20}, {float(i), 0, 20},
           i ? rgb(.24f, .30f, .35f) : rgb(.66f, .26f, .25f));
      line(hdc, c, {-20, 0, float(i)}, {20, 0, float(i)},
           i ? rgb(.24f, .30f, .35f) : rgb(.25f, .39f, .70f));
    }
  bool modelOnly=staticModelVisible&&!play&&!game.active;
  if (showShadows&&!modelOnly)
    for (U i = 0; i < scene.count; i++)
      shadow(hdc, c, scene.obj[i], sun);
  faceCount = 0;
  if(modelOnly)submitStaticPreview(c,sun);
  else {
  for (U i = 0; i < scene.count; i++) {
    const Object &o = scene.obj[i];
    if (outsideView(c, o))
      continue;
    bool sel = !play && i == scene.selected;
    submit(c, o, sun, sel);
  }
  submitSkin(c,sun);
  submitImportedSkin(c,sun);
  }
  visibleFaces = faceCount;
  gpuUsed = hdc != target && gpuMode && novaGpu::backend.render(surface,gpuMode,c,sun,materialMode);
  depthUsed = !gpuUsed && hdc != target && surface.render();
  if (!depthUsed && !gpuUsed)
    flushFaces(hdc, wireMode);
  if (hdc != target)
    BitBlt(target, 0, 0, w, h, hdc, 0, 0, 0x00CC0020);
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
