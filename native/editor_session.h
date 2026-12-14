#pragma once
#include "editor_fields.h"
DLL H CreateFontW(int, int, int, int, int, D, D, D, D, D, D, D, D, P);
DLL B QueryPerformanceFrequency(L *);
DLL B QueryPerformanceCounter(L *);
DLL H GetCurrentProcess();
struct MemoryInfo {
  D size, faults;
  W peak, current, rest[6];
};
DLL B K32GetProcessMemoryInfo(H, MemoryInfo *, D);
static H uiFont;
static P hardware = L"Select Detect to test Direct3D 11 hardware";
static int assetPage = 0, editing = -1;
static char entryText[20] = {};
static bool hasImportTime = false;
static float importMs = 0;
static L stamp() {
  L t = 0;
  QueryPerformanceCounter(&t);
  return t;
}
struct Perf {
  L hz = 0, start = 0, window = 0;
  U frames = 0;
  float fps = 0, paintMs = 0, firstMs = 0, ram = 0;
  float ms(L ticks) { return hz ? float(ticks) * 1000 / hz : 0; }
  void begin() {
    QueryPerformanceFrequency(&hz);
    start = window = stamp();
  }
  void end(L before) {
    L now = stamp();
    paintMs = ms(now - before);
    if (!firstMs)
      firstMs = ms(now - start);
    ++frames;
    if (hz && now - window >= hz) {
      fps = frames * float(hz) / (now - window);
      window = now;
      frames = 0;
      MemoryInfo info = {};
      info.size = sizeof(info);
      if (K32GetProcessMemoryInfo(GetCurrentProcess(), &info, sizeof(info)))
        ram = float(info.current) / 1048576;
    }
  }
};
static Perf stats;
static void logPerf() {
  wchar_t line[192] = L"Editor FPS ", num[32];
  auto addMetric = [&](P name, float val) {
    strAppend(line, name);
    floatText(num, val);
    strAppend(line, num);
  };
  addMetric(L"", stats.fps);
  addMetric(L" paint ms ", stats.paintMs);
  addMetric(L" first paint ms ", stats.firstMs);
  addMetric(L" working MiB ", stats.ram);
  if (hasImportTime)
    addMetric(L" Mesh ms ", importMs);
  strAppend(line, L"\r\n");
  char narrow[192] = {};
  for (int i = 0; line[i]; i++)
    narrow[i] = char(line[i]);
  trace(narrow);
}
static void meshName(wchar_t *b, U kind) {
  if (kind < 2) {
    strCopy(b, kind ? L"Diamond" : L"Cube");
    return;
  }
  auto src = assets.meshes[kind - 2].name;
  while (*src)
    *b++ = (wchar_t)*src++;
  *b = 0;
}
static void assetCommand(U id) {
  if (game.active)
    return;
  if (id == 68) {
    hardware = probeHardware();
    char note[80] = {};
    for (int i = 0; hardware[i]; i++)
      note[i] = char(hardware[i]);
    trace(note);
    trace("\r\n");
    contentTab = 3;
    lastAction = hardware;
  } else if (id == 69) {
    dockLeft = 240;
    dockRight = 266;
    dockBottom = 228;
  } else if (!play) {
    if (id == 66) {
      if (assets.count >= MaxMeshes) {
        MessageBoxW(wnd,
                    L"Mesh library full. Save and reopen the scene to release "
                    L"unused assets.",
                    L"NOVA ENGINE", 0x30);
        return;
      }
      if (!importDialog())
        return;
      importMs = stats.ms(lastImportTicks);
      hasImportTime = true;
      lastAction = L"Imported mesh   /   Geometry embedded on save";
    } else if (id == 67) {
      if (!confirmDiscard())
        return;
      if (assets.count == MaxMeshes) {
        MessageBoxW(wnd,
                    L"Save and reopen the scene to release unused mesh slots.",
                    L"NOVA ENGINE", 0x30);
        return;
      }
      history.record(scene);
      if (!district(scene, assets))
        return;
      dirty = true;
      yaw = 19;
      pitch = 24;
      panx = 0;
      panz = 0;
      zoom = 17;
      showGrid = false;
      lastAction = L"Harbor district   /   Editable street scene";
    }
    contentTab = category = 0;
    sceneSearch[0] = assetSearch[0] = 0;
    assetPage = 0;
    scrollIndex = id == 66 ? int(scene.selected) : 0;
    rootExpanded = true;
  }
  status();
  InvalidateRect(wnd, nullptr, 0);
}
static void typeField(W c) {
  if (c == 27) {
    editing = -1;
    return;
  }
  if (c == 13) {
    if (scene.count && !play) {
      Object o = scene.obj[scene.selected];
      if (!editField(o, editing, entryText)) {
        lastAction = L"Invalid transform. Check size or coordinate range.";
        return;
      }
      history.record(scene);
      scene.obj[scene.selected] = o;
      dirty = true;
      status();
    }
    editing = -1;
    return;
  }
  U n = 0;
  while (entryText[n])
    ++n;
  if (c == 8 && n)
    entryText[n - 1] = 0;
  else if (n < sizeof(entryText) - 1 &&
           ((c >= '0' && c <= '9') || c == '-' || c == '.' || c == '+')) {
    entryText[n] = char(c);
    entryText[n + 1] = 0;
  }
}
