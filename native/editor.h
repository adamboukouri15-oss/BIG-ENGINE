#pragma once
struct Hit {
  Region r;
  U id;
  bool enabled;
};
static int dockLeft = 220, dockRight = 260, dockBottom = 205, resizeDock = 0,
           searchFocus = 0, assetDrag = -1;
static unsigned contentTab = 0, category = 0, inspectorTab = 0;
static wchar_t sceneSearch[48] = {}, assetSearch[48] = {};
static bool rootExpanded = true;
static const wchar_t *lastAction = L"Editor ready";
static Hit hits[256];
static int hitCount = 0, scrollIndex = 0;
static bool dragging = false;
static int lastX = 0, lastY = 0, startX = 0, startY = 0;
static bool moved = false;
static Layout uiLayout;
static int dragAxis = -1;
static Object dragStart;
static float dragDX = 0, dragDY = 0, dragScale = 1;
static bool dragRecorded = false;
static void rectFill(H dc, Region a, D c) {
  if (a.w <= 0 || a.h <= 0)
    return;
  Rect r = {a.x, a.y, a.x + a.w, a.y + a.h};
  SetDCBrushColor(dc, c);
  FillRect(dc, &r, GetStockObject(18));
}
static void label(H dc, Region a, P t, D c, U flags = 0) {
  if (a.w <= 0 || a.h <= 0)
    return;
  Rect r = {a.x, a.y, a.x + a.w, a.y + a.h};
  SetTextColor(dc, c);
  DrawTextW(dc, t, -1, &r, 0x20 | 4 | 0x8000 | 0x800 | flags);
}
static void strCopy(wchar_t *b, P s) {
  while (*s)
    *b++ = *s++;
  *b = 0;
}
static void strAppend(wchar_t *b, P s) {
  while (*b)
    b++;
  strCopy(b, s);
}
static void uintText(wchar_t *b, U n) {
  wchar_t tmp[12];
  int j = 0;
  do {
    tmp[j++] = wchar_t(L'0' + n % 10);
    n /= 10;
  } while (n);
  while (j)
    *b++ = tmp[--j];
  *b = 0;
}
static void floatText(wchar_t *b, float v) {
  if (v < 0) {
    *b++ = L'-';
    v = -v;
  }
  U n = (U)(v * 100 + .5f);
  uintText(b, n / 100);
  while (*b)
    b++;
  *b++ = L'.';
  *b++ = wchar_t(L'0' + (n / 10) % 10);
  *b++ = wchar_t(L'0' + n % 10);
  *b = 0;
}
#include "editor_session.h"
static void button(H dc, Region a, P t, U id, bool en = true,
                   bool active = false) {
  if (a.w < 8 || a.h < 8)
    return;
  rectFill(dc, a, active ? rgb(.53f, .5f, .95f) : rgb(.22f, .23f, .32f));
  rectFill(dc, {a.x + 1, a.y + 1, a.w - 2, a.h - 2},
           active ? rgb(.29f, .24f, .61f)
           : en   ? rgb(.15f, .16f, .235f)
                  : rgb(.12f, .13f, .15f));
  bool icon = id == 12 || id == 13 || id == 44;
  if (icon) {
    D ink = en ? rgb(.95f, .94f, 1) : rgb(.45f, .45f, .55f);
    int x = a.x + 7, y = a.y + 9;
    if (id == 12)
      for (int i = 0; i < 6; i++)
        rectFill(dc, {x + i, y + i * 4 / 5, 1, 10 - 2 * (i * 4 / 5)}, ink);
    if (id == 13)
      rectFill(dc, {x, y, 9, 9}, ink);
    if (id == 44) {
      rectFill(dc, {x, y, 3, 9}, ink);
      rectFill(dc, {x + 5, y, 3, 9}, ink);
    }
  }
  label(dc, {a.x + (icon ? 16 : 3), a.y, a.w - (icon ? 18 : 6), a.h}, t,
        en ? rgb(.91f, .94f, .98f) : rgb(.42f, .48f, .55f), 1);
  if (hitCount < 256)
    hits[hitCount++] = {a, id, en};
}
#include "browser_panel.h"
struct Gizmo {
  Screen center, end[3];
  bool visible[3];
};
static Gizmo gizmo() {
  Gizmo g = {};
  if (!scene.count || play || !gizmoMode)
    return g;
  auto v = uiLayout.view;
  Camera c = makeCamera(v.w, v.h, yaw, pitch, zoom, panx, panz);
  auto &o = scene.obj[scene.selected];
  Vec pt = {o.x, o.y, o.z};
  if (!project(c, cameraPoint(c, pt), g.center))
    return g;
  float len = bounded(cameraPoint(c, pt).z * .14f, .25f, 12.f);
  for (int a = 0; a < 3; a++) {
    Vec q = pt;
    if (a == 0)
      q.x += len;
    if (a == 1)
      q.y += len;
    if (a == 2)
      q.z += len;
    if (gizmoMode == 2 && a != 1)
      continue;
    if (project(c, cameraPoint(c, q), g.end[a])) {
      float dx = float(g.end[a].x - g.center.x),
            dy = float(g.end[a].y - g.center.y);
      g.visible[a] = dx * dx + dy * dy > 100;
    }
  }
  return g;
}
static void paintGizmo(H d) {
  Gizmo g = gizmo();
  auto v = uiLayout.view;
  H pen = SelectObject(d, GetStockObject(19));
  D colors[] = {rgb(.99f, .30f, .30f), rgb(.3f, .95f, .46f),
                rgb(.35f, .65f, 1)};
  const wchar_t *names[] = {L"X", L"Y", L"Z"};
  for (int a = 0; a < 3; a++)
    if (g.visible[a]) {
      int x = v.x + g.end[a].x, y = v.y + g.end[a].y;
      SetDCPenColor(d, colors[a]);
      MoveToEx(d, v.x + g.center.x, v.y + g.center.y, nullptr);
      LineTo(d, x, y);
      rectFill(d, {x - 4, y - 4, 9, 9}, colors[a]);
      label(d, {x + 5, y - 10, 18, 20}, names[a], colors[a]);
    }
  if (pen)
    SelectObject(d, pen);
}
static bool startGizmo(int x, int y) {
  Gizmo g = gizmo();
  auto v = uiLayout.view;
  for (int a = 0; a < 3; a++)
    if (g.visible[a]) {
      float dx = x - v.x - g.end[a].x, dy = y - v.y - g.end[a].y;
      if (dx * dx + dy * dy <= 144) {
        dragAxis = a;
        dragStart = scene.obj[scene.selected];
        dragDX = float(g.end[a].x - g.center.x);
        dragDY = float(g.end[a].y - g.center.y);
        Camera c = makeCamera(v.w, v.h, yaw, pitch, zoom, panx, panz);
        dragScale = bounded(
            cameraPoint(c, {dragStart.x, dragStart.y, dragStart.z}).z * .14f,
            .25f, 12.f);
        dragRecorded = false;
        startX = x;
        startY = y;
        SetCapture(wnd);
        return true;
      }
    }
  return false;
}
static void paintEditor(H target, int w, int h) {
  if (!ready || w <= 0 || h <= 0)
    return;
  uiLayout = layoutFor(w, h, dockLeft, dockRight, dockBottom);
  Layout a = uiLayout;
  hitCount = 0;
  H mem = CreateCompatibleDC(target),
    bmp = mem ? CreateCompatibleBitmap(target, w, h) : nullptr;
  H old = bmp ? SelectObject(mem, bmp) : nullptr;
  H d = old ? mem : target;
  H font = SelectObject(d, uiFont ? uiFont : GetStockObject(17));
  SetBkMode(d, 1);
  D bg = rgb(.065f, .069f, .113f), panel = rgb(.105f, .112f, .17f),
    edge = rgb(.22f, .22f, .31f), text = rgb(.86f, .88f, .91f),
    muted = rgb(.60f, .64f, .69f), accent = rgb(.62f, .64f, 1);
  rectFill(d, {0, 0, w, h}, bg);
  rectFill(d, a.top, panel);
  rectFill(d, {0, a.top.h - 1, w, 1}, edge);
  for (int i = 0; i < 3; i++)
    rectFill(d, {9 + 5 * i, 15 - i * 2, 4, 12 + i * 2},
             i == 2 ? accent : rgb(.42f, .35f, .92f));
  label(d, {29, 0, 83, 38}, L"BIG ENGINE", accent);
  int bx = 115;
  int bw = w < 850 ? 40 : 52;
  button(d, {bx, 6, bw, 27}, L"New", 11, !play);
  bx += bw + 3;
  button(d, {bx, 6, bw, 27}, L"Open", 5, !play);
  bx += bw + 3;
  button(d, {bx, 6, bw, 27}, L"Save", 4, !play);
  bx += bw + 3;
  button(d, {bx, 6, bw, 27}, L"Undo", 19, !play && history.nu);
  bx += bw + 3;
  button(d, {bx, 6, bw, 27}, L"Redo", 20, !play && history.nr);
  int center = w / 2 - 103;
  if (center < bx + bw + 8)
    center = bx + bw + 8;
  button(d, {center, 6, 60, 27}, L"Play", 12, !play, !play);
  button(d, {center + 64, 6, 76, 27}, paused ? L"Resume" : L"Pause", 44, play,
         paused);
  button(d, {center + 144, 6, 61, 27}, L"Stop", 13, play);
  if (w > 1160)
    button(d, {w - 326, 6, 89, 27}, L"District", 67, !play);
  if (w > 900)
    button(d, {w - 126, 6, 116, 27}, L"Update Center", 18, !play);
  if (w > 1040)
    button(d, {w - 232, 6, 100, 27}, L"Crystal Quest", 65, !play);
  rectFill(d, a.left, panel);
  rectFill(d, a.right, panel);
  rectFill(d, {a.left.w - 2, a.left.y, 2, a.left.h}, edge);
  rectFill(d, {a.right.x, a.right.y, 2, a.right.h}, edge);
  label(d, {8, a.left.y + 2, a.left.w - 16, 24},
        L"SCENE    /    World Outliner", text);
  button(d, {6, a.left.y + 29, a.left.w - 12, 24},
         *sceneSearch ? sceneSearch : L"Search objects...", 45, true,
         searchFocus == 1);
  button(d, {6, a.left.y + 58, a.left.w - 12, 23},
         rootExpanded ? L"- World_Scene" : L"+ World_Scene", 46, true,
         rootExpanded);
  wchar_t n[16];
  int filtered[128], total = 0;
  for (U i = 0; i < scene.count; i++) {
    wchar_t name[64];
    meshName(name, scene.obj[i].kind);
    strAppend(name, L"  ");
    uintText(n, i + 1);
    strAppend(name, n);
    if (matchesText(name, sceneSearch))
      filtered[total++] = i;
  }
  int rows = (a.left.h - 125) / 23;
  if (rows < 0)
    rows = 0;
  int maxScroll = total > rows ? total - rows : 0;
  scrollIndex = clampInt(scrollIndex, 0, maxScroll);
  if (rootExpanded)
    for (int j = 0; j < rows && j + scrollIndex < total; j++) {
      int i = filtered[j + scrollIndex];
      Region row = {6, a.left.y + 83 + j * 23, a.left.w - 12, 22};
      rectFill(d, row,
               i == (int)scene.selected ? rgb(.27f, .23f, .56f) : panel);
      wchar_t name[64];
      meshName(name, scene.obj[i].kind);
      strAppend(name, L"  ");
      uintText(n, i + 1);
      strAppend(name, n);
      rectFill(d, {row.x + 12, row.y + 7, 9, 9},
               scene.obj[i].kind ? rgb(.91f, .64f, .30f) : accent);
      label(d, {row.x + 27, row.y, row.w - 30, row.h}, name, text);
      if (hitCount < 256)
        hits[hitCount++] = {row, 1000 + (U)i, !play};
    }
  if (a.left.h > 110) {
    int yy = a.left.y + a.left.h - 29;
    button(d, {6, yy, 36, 23}, L"+", 6, !play);
    button(d, {45, yy, 44, 23}, L"Del", 8, !play && scene.count);
    if (a.left.w > 135)
      button(d, {92, yy, a.left.w - 98, 23}, L"Copy", 21,
             !play && scene.count &&
                 fits(scene, assets, scene.obj[scene.selected].kind));
  }
  // Draw the renderer only within viewport; clipping protects side panels.
  int dcState = SaveDC(d);
  if (dcState) {
    IntersectClipRect(d, a.view.x, a.view.y, a.view.x + a.view.w,
                      a.view.y + a.view.h);
    SetViewportOrgEx(d, a.view.x, a.view.y, nullptr);
    draw(d, a.view.w, a.view.h);
    RestoreDC(d, dcState);
  } else
    rectFill(d, a.view, bg);
  int gizState = SaveDC(d);
  if (gizState) {
    IntersectClipRect(d, a.view.x, a.view.y, a.view.x + a.view.w,
                      a.view.y + a.view.h);
    paintGizmo(d);
    RestoreDC(d, gizState);
  }
  rectFill(d, {a.view.x + 8, a.view.y + 8, 128, 23}, bg);
  label(d, {a.view.x + 13, a.view.y + 8, 118, 23},
        play ? (paused ? L"PAUSED" : L"SIMULATION / PLAY")
             : L"Perspective   /   3D",
        text);
  if (!game.active && a.view.w >= 250 && a.view.h > 100) {
    int gx = a.view.x + 8, gy = a.view.y + 35;
    button(d, {gx, gy, 48, 24}, L"Orbit", 22, !play, gizmoMode == 0);
    button(d, {gx + 50, gy, 48, 24}, L"Move", 23, !play, gizmoMode == 1);
    button(d, {gx + 100, gy, 48, 24}, L"Rotate", 24, !play, gizmoMode == 2);
    button(d, {gx + 150, gy, 48, 24}, L"Scale", 25 + 1, !play, gizmoMode == 3);
    button(d, {gx + 200, gy, 45, 24}, L"Snap", 25, !play, snapMode);
  }
  if (!game.active && a.view.w >= 360)
    button(d, {a.view.x + a.view.w - 91, a.view.y + 8, 82, 23},
           wireMode ? L"Wireframe" : L"Lit", 47, true, wireMode);
  if (a.view.h > 100) {
    rectFill(d, {a.view.x + 8, a.view.y + a.view.h - 30, a.view.w - 16, 22},
             bg);
    label(d, {a.view.x + 13, a.view.y + a.view.h - 30, a.view.w - 26, 22},
          game.active ? L"WASD / Arrows: move | Space: jump | Esc: stop"
                      : L"Drag: orbit   Click: select   Wheel: zoom",
          muted);
  }
  if (game.active) {
    wchar_t score[80] = L"CRYSTAL QUEST | Gems: ";
    uintText(n, game.collected);
    strAppend(score, n);
    strAppend(score, L" / ");
    uintText(n, game.total);
    strAppend(score, n);
    rectFill(d, {a.view.x + 8, a.view.y + 8, a.view.w - 16, 32}, bg);
    label(d, {a.view.x + 15, a.view.y + 8, a.view.w - 30, 32}, score, accent);
    if (game.won) {
      rectFill(d, {a.view.x + 8, a.view.y + 50, a.view.w - 16, 56}, bg);
      label(d, {a.view.x + 12, a.view.y + 50, a.view.w - 24, 56},
            L"YOU WIN! All crystals collected. Esc to return.", text, 1);
    }
  }
  int rx = a.right.x + 9, rw = a.right.w - 18, y = a.right.y + 3;
  label(d, {rx, y, rw, 24}, L"DETAILS     /     Inspector", text);
  y += 30;
  if (scene.count) {
    Object &o = scene.obj[scene.selected];
    wchar_t name[64];
    meshName(name, o.kind);
    strAppend(name, L"  ");
    uintText(n, scene.selected + 1);
    strAppend(name, n);
    label(d, {rx, y, rw, 23}, name, accent);
    y += 28;
    int tw = (rw - 4) / 3;
    button(d, {rx, y, tw, 23}, L"Transform", 48, true, inspectorTab == 0);
    button(d, {rx + tw + 2, y, tw, 23}, L"Material", 49, true,
           inspectorTab == 1);
    button(d, {rx + 2 * (tw + 2), y, tw, 23}, L"Physics", 50, true,
           inspectorTab == 2);
    y += 30;
    if (inspectorTab == 0) {
      const wchar_t *labels[] = {L"X", L"Y", L"Z", L"Y rotation",
                                 L"X", L"Y", L"Z"};
      float vals[] = {o.x, o.y, o.z, o.angle, o.sx, o.sy, o.sz};
      int rh = 25;
      for (U i = 0; i < 7; i++) {
        if (i == 0 || i == 3 || i == 4) {
          rectFill(d, {rx, y, rw, 21}, bg);
          label(d, {rx + 5, y, rw - 8, 21},
                i == 0   ? L"Position"
                : i == 3 ? L"Rotation"
                         : L"Scale",
                muted);
          y += 23;
        }
        if (y + rh > a.right.y + a.right.h - 30)
          break;
        int lw = rw < 160 ? 43 : 60;
        label(d, {rx, y, lw, rh - 3}, labels[i],
              i == 0 || i == 4   ? rgb(.98f, .50f, .47f)
              : i == 1 || i == 5 ? rgb(.54f, .84f, .61f)
              : i == 2 || i == 6 ? rgb(.52f, .72f, .99f)
                                 : text);
        button(d, {rx + lw, y, 23, rh - 3}, L"-", 100 + i * 2, !play);
        wchar_t value[32];
        floatText(value, vals[i]);
        int valw = rw - lw - 52;
        if (editing == int(i)) {
          int t = 0;
          while (entryText[t]) {
            value[t] = entryText[t];
            t++;
          }
          value[t++] = L'|';
          value[t] = 0;
        }
        button(d, {rx + lw + 25, y, valw, rh - 3}, value, 200 + i, !play,
               editing == int(i));
        button(d, {rx + rw - 23, y, 23, rh - 3}, L"+", 101 + i * 2, !play);
        y += rh;
      }
    } else if (inspectorTab == 1) {
      label(d, {rx, y, rw, 24}, L"Mesh Renderer", muted);
      y += 28;
      label(d, {rx, y, rw, 23}, name, text);
      y += 28;
      rectFill(d, {rx, y, rw, 38}, rgb(o.r, o.g, o.b));
      y += 45;
      button(d, {rx, y, rw, 28}, L"Edit material color", 17, !play);
      y += 36;
      label(d, {rx, y, rw, 24}, L"Lighting / viewport", muted);
      y += 28;
      button(d, {rx, y, rw, 24}, L"Studio", 27, true, lightMode == 0);
      y += 28;
      button(d, {rx, y, rw, 24}, L"Daylight", 28, true, lightMode == 1);
      y += 28;
      button(d, {rx, y, rw, 24}, L"Sunset", 29, true, lightMode == 2);
      y += 28;
      button(d, {rx, y, rw, 24}, L"Ground shadows", 30, true, showShadows);
    } else {
      label(d, {rx, y, rw, 24}, L"Physics / Collider", muted);
      y += 28;
      button(d, {rx, y, rw, 26}, o.dynamic ? L"Rigid body" : L"Static body", 10,
             !play, o.dynamic);
      y += 34;
      label(d, {rx, y, rw, 24}, L"Collider: AABB", text);
      y += 30;
      label(d, {rx, y, rw, 24}, L"Gravity", muted);
      y += 26;
      button(d, {rx, y, rw, 24}, L"Earth", 32, true,
             physicsSettings.gravity == 9.81f);
      y += 28;
      button(d, {rx, y, rw, 24}, L"Moon", 33, true,
             physicsSettings.gravity == 1.62f);
      y += 28;
      button(d, {rx, y, rw, 24}, L"Zero", 34, true,
             physicsSettings.gravity == 0);
      y += 30;
      button(d, {rx, y, rw, 24}, L"Bounce medium", 39, true,
             physicsSettings.bounce == .4f);
      y += 28;
      button(d, {rx, y, rw, 24}, L"Impulse +X", 41, play && o.dynamic);
    }
    if (o.kind >= 2 && y + 30 < a.right.y + a.right.h) {
      auto &mesh = assets.meshes[o.kind - 2];
      wchar_t details[90] = L"OBJ    ";
      uintText(n, mesh.vertices);
      strAppend(details, n);
      strAppend(details, L" vertices    ");
      uintText(n, mesh.triangles);
      strAppend(details, n);
      strAppend(details, L" tris");
      label(d, {rx, y + 4, rw, 25}, details, accent);
    }
  } else
    label(d, {rx, y, rw, 26}, L"No object selected", muted);
  browser(d, a.bottom, bg, panel, text, accent, muted);
  rectFill(d, {0, h - 22, w, 22}, bg);
  wchar_t info[128] = L"Objects: ";
  uintText(n, scene.count);
  strAppend(info, n);
  strAppend(info,
            play ? (paused ? L" | Paused" : L" | Physics 60 Hz") : L" | Edit");
  strAppend(info, dirty ? L" | Unsaved" : L" | Ready");
  label(d, {9, h - 22, w - 160, 22}, info, muted);
  label(d, {w - 148, h - 22, 140, 22}, L"GDI  /  Windows x64", accent);
  if (font)
    SelectObject(d, font);
  if (old) {
    BitBlt(target, 0, 0, w, h, mem, 0, 0, 0x00CC0020);
    SelectObject(mem, old);
  }
  if (bmp)
    DeleteObject(bmp);
  if (mem)
    DeleteDC(mem);
}
static void uiAction(U id) {
  if (id >= 200 && id < 207 && !play && scene.count) {
    editing = int(id - 200);
    entryText[0] = 0;
    searchFocus = 0;
    InvalidateRect(wnd, nullptr, 0);
    return;
  }
  if (id == 70 || id == 71 || id == 72) {
    if (id == 70)
      contentTab = 3;
    else
      assetPage += id == 71 ? -1 : 1;
    searchFocus = 0;
    InvalidateRect(wnd, nullptr, 0);
    return;
  }
  if (id == 65) {
    searchFocus = 0;
    launchGame();
    return;
  }
  if (game.active && id != 13 && id != 44 && id != 47 && id != 53 && id != 51 &&
      id != 52)
    return;
  if (id == 44) {
    if (play) {
      paused = !paused;
      lastTick = GetTickCount64();
      simulationClock.reset();
      InvalidateRect(wnd, nullptr, 0);
    }
    return;
  }
  if (id == 45 || id == 54) {
    searchFocus = id == 45 ? 1 : 2;
    InvalidateRect(wnd, nullptr, 0);
    return;
  }
  searchFocus = 0;
  if (id == 46) {
    rootExpanded = !rootExpanded;
  } else if (id == 47) {
    wireMode = !wireMode;
  } else if (id >= 48 && id <= 50) {
    inspectorTab = id - 48;
  } else if (id >= 51 && id <= 53) {
    contentTab = id - 51;
    category = 0;
    assetPage = 0;
  } else if (id >= 55 && id <= 57) {
    category = id - 55;
  } else if (id >= 62 && id <= 64) {
    if (!play && scene.count) {
      history.record(scene);
      applyColor(scene.obj[scene.selected], id == 62   ? 0xa8846b
                                            : id == 63 ? 0x75b5d4
                                                       : 0x5e8c4d);
      dirty = true;
      lastAction = L"Material applied";
    }
  } else if (id >= 60 && id <= 61) {
    cmd(id == 60 ? 6 : 7);
  } else if (id == 12) {
    if (!play)
      toggle();
    return;
  }
  if (id == 13) {
    if (play)
      toggle();
    return;
  }
  if (id == 14) {
    if (!play && scene.count) {
      Object &o = scene.obj[scene.selected];
      panx = o.x;
      panz = o.z;
      zoom = 6 + 2 * (o.sx + o.sy + o.sz) / 3;
    }
  } else if (id == 15) {
    scrollIndex--;
  } else if (id == 16) {
    scrollIndex++;
  } else if (id == 17) {
    chooseMaterial();
    return;
  } else if (id >= 1000 && id < 1128) {
    if (!play && id - 1000 < scene.count)
      scene.selected = id - 1000;
  } else if (id >= 100 && id < 114) {
    if (!play && scene.count) {
      Object next = scene.obj[scene.selected];
      if (adjustObject(next, (id - 100) / 2, id % 2 ? 1 : -1)) {
        history.record(scene);
        scene.obj[scene.selected] = next;
        dirty = true;
      }
    }
  } else {
    cmd(id);
    if ((id == 6 || id == 7) && scene.count)
      scrollIndex = (int)scene.selected;
    if (id == 3 || id == 5 || id == 11)
      scrollIndex = 0;
  }
  status();
  InvalidateRect(wnd, nullptr, 0);
}
static void selectAt(int x, int y) {
  Region v = uiLayout.view;
  Camera c = makeCamera(v.w, v.h, yaw, pitch, zoom, panx, panz);
  float best = 1e20f;
  U found = scene.count;
  for (U i = 0; i < scene.count; i++) {
    Object &o = scene.obj[i];
    Vec p = cameraPoint(c, {o.x, o.y, o.z});
    Screen q;
    if (!project(c, p, q))
      continue;
    float dx = x - v.x - q.x, dy = y - v.y - q.y,
          rr = bounded(c.focal * (o.sx + o.sy + o.sz) / 6 / p.z, 12, 100);
    float dist = dx * dx + dy * dy;
    if (dist <= rr * rr && dist < best) {
      best = dist;
      found = i;
    }
  }
  if (found < scene.count) {
    scene.selected = found;
    scrollIndex = (int)found;
    InvalidateRect(wnd, nullptr, 0);
  }
}
