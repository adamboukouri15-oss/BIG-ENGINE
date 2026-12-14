#include "core.h"
#include "nova_version.h"
#include "editor_tools.h"
#include "gameplay.h"
#include "runtime.h"
#include "animation.h"
#include "skeleton.h"
#include "skinning.h"
#include "motion_controller.h"
#include "gltf_rig.h"
static novaGltf::ImportedRig importedRig,rigScratch;
static bool importedVisible=false,importedPreview=false;
static float importedTime=0;
static MotionController locomotion;
static Skeleton demoRig;
static DemoSkin demoSkin;
static bool skinVisible=false;
static bool rigVisible=false,rigPreview=false;
static Motion selectedMotion=Motion::walk;
static AnimClip animationClip;
static bool animationPreview=false;
static unsigned animationTarget=0;
#include "ui_layout.h"
#ifdef NOVA_JOLT_EDITOR
#include "jolt_editor_api.h"
static bool preferJolt=false,joltActive=false;
#endif
static GameSession game;
static GameInput gameInput;
static float cameraBefore[5];
static bool gridBefore = true;
static PhysicsWorld physics;
static PhysicsSettings physicsSettings;
using U = unsigned;
using D = unsigned long;
using I = long;
using W = unsigned long long;
using L = long long;
using H = void *;
using B = int;
using P = const wchar_t *;
#define DLL extern "C" __declspec(dllimport)
struct Rect {
  I left, top, right, bottom;
};
struct Point {
  I x, y;
};
struct Msg {
  H hwnd;
  U message;
  W wParam;
  L lParam;
  D time;
  Point pt;
  D lPrivate;
};
using Proc = L (*)(H, U, W, L);
struct WC {
  U style;
  Proc proc;
  int cls, win;
  H inst, icon, cursor, bg;
  P menu, name;
};
struct Paint {
  H dc;
  B erase;
  Rect rect;
  B restore, inc;
  unsigned char reserved[32];
};
struct PFD {
  unsigned short size, version;
  D flags;
  unsigned char pixel, color, red, rs, green, gs, blue, bs, alpha, as, accum,
      ar, ag, ab, aa, depth, stencil, aux, layer, res;
  D mask, visible, damage;
};
struct OFN {
  D size;
  H owner, instance;
  P filter;
  wchar_t *custom;
  D maxCustom, index;
  wchar_t *file;
  D maxFile;
  wchar_t *titleFile;
  D maxTitle;
  P initial, title;
  D flags;
  unsigned short off, ext;
  P defExt;
  L cust;
  H hook;
  P templ;
  H reserved;
  D reserved2, flagsEx;
};
DLL D GetTempPathW(D, wchar_t *);
DLL B SetFilePointerEx(H, L, L *, D);
DLL B FlushFileBuffers(H);
DLL W GetTickCount64();
DLL H GetModuleHandleW(P);
DLL void ExitProcess(U);
DLL H CreateFileW(P, D, D, H, D, D, H);
DLL B WriteFile(H, const void *, D, D *, H);
DLL B ReadFile(H, void *, D, D *, H);
DLL B CloseHandle(H);
DLL D GetFileSize(H, D *);
DLL unsigned short RegisterClassW(const WC *);
DLL H CreateWindowExW(D, P, P, D, int, int, int, int, H, H, H, H);
DLL L DefWindowProcW(H, U, W, L);
DLL B ShowWindow(H, int);
DLL B UpdateWindow(H);
DLL B GetMessageW(Msg *, H, U, U);
DLL B PeekMessageW(Msg *, H, U, U, U);
DLL H SetCursor(H);
DLL B TranslateMessage(const Msg *);
DLL L DispatchMessageW(const Msg *);
DLL void PostQuitMessage(int);
DLL H GetDC(H);
DLL int ReleaseDC(H, H);
DLL B GetClientRect(H, Rect *);
DLL W SetTimer(H, W, U, H);
DLL B KillTimer(H, W);
DLL B SetWindowTextW(H, P);
DLL H LoadCursorW(H, P);
DLL H LoadIconW(H, P);
DLL H CreateMenu();
DLL H CreatePopupMenu();
DLL B GetCursorPos(Point *);
DLL B DestroyMenu(H);
DLL U TrackPopupMenu(H, U, int, int, int, H, const Rect *);
DLL B AppendMenuW(H, U, W, P);
DLL int MessageBoxW(H, P, P, U);
DLL B DestroyWindow(H);
DLL B ValidateRect(H, const Rect *);
DLL short GetKeyState(int);
DLL B InvalidateRect(H, const Rect *, B);
DLL H BeginPaint(H, Paint *);
DLL B EndPaint(H, const Paint *);
DLL H CreateCompatibleDC(H);
DLL H CreateCompatibleBitmap(H, int, int);
DLL H SelectObject(H, H);
DLL B DeleteObject(H);
DLL B DeleteDC(H);
DLL B BitBlt(H, int, int, int, int, H, int, int, D);
DLL H GetStockObject(int);
DLL D SetDCBrushColor(H, D);
DLL D SetDCPenColor(H, D);
DLL B Polygon(H, const Point *, int);
DLL B MoveToEx(H, int, int, Point *);
DLL B LineTo(H, int, int);
DLL int FillRect(H, const Rect *, H);
DLL int ChoosePixelFormat(H, const PFD *);
DLL B SetPixelFormat(H, int, const PFD *);
DLL B SwapBuffers(H);
DLL H wglCreateContext(H);
DLL B wglMakeCurrent(H, H);
DLL B wglDeleteContext(H);
DLL B GetOpenFileNameW(OFN *);
DLL B GetSaveFileNameW(OFN *);
struct CC {
  D size;
  H owner, instance;
  D result;
  D *custom;
  D flags;
  L data;
  H hook;
  P templ;
};
DLL B ChooseColorW(CC *);
DLL void glViewport(int, int, int, int);
DLL void glClearColor(float, float, float, float);
DLL void glClear(U);
DLL void glEnable(U);
DLL void glDisable(U);
DLL void glMatrixMode(U);
DLL void glLoadIdentity();
DLL void glFrustum(double, double, double, double, double, double);
DLL void glTranslatef(float, float, float);
DLL void glRotatef(float, float, float, float);
DLL void glScalef(float, float, float);
DLL void glPushMatrix();
DLL void glPopMatrix();
DLL void glBegin(U);
DLL void glEnd();
DLL void glColor3f(float, float, float);
DLL void glVertex3f(float, float, float);
DLL void glLineWidth(float);
DLL void glPolygonMode(U, U);
#ifdef NOVA_JOLT_EDITOR
extern "C" void *memset(void *,int,unsigned long long);
extern "C" void *memcpy(void *,const void *,unsigned long long);
#else
extern "C" void *memset(void *p, int v, unsigned long long n) {
  auto *d = (unsigned char *)p;
  for (unsigned long long i = 0; i < n; i++)
    d[i] = (unsigned char)v;
  return p;
}
extern "C" void *memcpy(void *d, const void *s, unsigned long long n) {
  auto *a = (unsigned char *)d;
  auto *b = (const unsigned char *)s;
  for (unsigned long long i = 0; i < n; i++)
    a[i] = b[i];
  return d;
}
extern "C" int _fltused = 0;
#endif
DLL int SaveDC(H);
DLL B RestoreDC(H, int);
DLL B SetViewportOrgEx(H, int, int, Point *);
DLL int IntersectClipRect(H, int, int, int, int);
DLL D SetTextColor(H, D);
DLL int SetBkMode(H, int);
DLL int DrawTextW(H, P, int, Rect *, U);
DLL H SetCapture(H);
DLL B ReleaseCapture();
DLL H SetFocus(H);
struct Startup {
  D cb;
  wchar_t *reserved;
  wchar_t *desktop;
  wchar_t *title;
  D x, y, xSize, ySize, xCount, yCount, fill, flags;
  unsigned short show, reserved2;
  unsigned char *reserved3;
  H in, out, err;
};
struct ProcessInfo {
  H process, thread;
  D pid, tid;
};
DLL D GetSystemDirectoryW(wchar_t *, D);
DLL D GetCurrentProcessId();
DLL B CreateProcessW(P, wchar_t *, H, H, B, D, H, P, Startup *, ProcessInfo *);
DLL B GetExitCodeProcess(H, D *);
#include "update_script.h"
static H updateProcess = nullptr;
static wchar_t updateCommand[32767];
static History history;
static const wchar_t *lastAction = L"Editor ready";
static unsigned gizmoMode = 1;
static bool snapMode = false;
static H wnd, dc, rc;
static Scene scene, saved, loaded;
static bool play = false, ready = false, dirty = false;
static float yaw = 35, pitch = 24, zoom = 12, panx = 0, panz = 0;
static H arrow = nullptr;
static W heartbeat = 0;
static W lastTick = 0;
static RuntimeClock simulationClock;
static void trace(const char *text) {
  wchar_t path[1024] = {};
  D n = GetTempPathW(900, path);
  if (!n || n >= 900)
    return;
  const wchar_t *name = NOVA_LOG_W;
  for (D i = 0; name[i] || i == 0; i++) {
    path[n + i] = name[i];
    path[n + i + 1] = 0;
  }
  H f = CreateFileW(path, 0x40000000, 1, nullptr, 4, 0x80, nullptr);
  if (f == (H)(L)-1)
    return;
  SetFilePointerEx(f, 0, nullptr, 2);
  D len = 0, written = 0;
  while (text[len])
    len++;
  WriteFile(f, text, len, &written, nullptr);
  FlushFileBuffers(f);
  CloseHandle(f);
}
static void status() {
  if (!wnd)
    return;
  wchar_t title[128] = {};
  const wchar_t *base =
      play    ? L"NOVA ENGINE V" NOVA_VERSION_W L" (editor dev) | PLAY | UI tick "
      : dirty ? L"NOVA ENGINE V" NOVA_VERSION_W L" (editor dev) | EDIT * | UI tick "
              : L"NOVA ENGINE V" NOVA_VERSION_W L" (editor dev) | EDIT | UI tick ";
  unsigned n = 0;
  while (base[n]) {
    title[n] = base[n];
    n++;
  }
  wchar_t d[24];
  int k = 0;
  W v = heartbeat;
  do {
    d[k++] = wchar_t(L'0' + v % 10);
    v /= 10;
  } while (v && k < 24);
  while (k)
    title[n++] = d[--k];
  title[n] = 0;
  SetWindowTextW(wnd, title);
}
#include "render_math.h"
#include "workspace.h"
static bool wireMode = false, paused = false;
#include "lighting.h"
static unsigned lightMode = 0;
static bool showShadows = true, showGrid = true;
#include "assets.h"
#include "district.h"
#include "graphics_probe.h"
static Library assets;
#include "import_obj.h"
#include "win_rig_import.h"
#include "software_renderer.h"
static void cmd(U id);
static void paintEditor(H target, int w, int h);
static bool confirmDiscard() {
  return !dirty || MessageBoxW(wnd, L"Discard unsaved native scene changes?",
                               L"NOVA ENGINE", 0x34) == 6;
}
DLL B MoveFileExW(P, P, D);
DLL B DeleteFileW(P);
#include "win_project.h"
#include "win_animation.h"
using ExceptionFilter = I (*)(void *);
DLL ExceptionFilter SetUnhandledExceptionFilter(ExceptionFilter);
static I reportCrash(void *info) {
  // EXCEPTION_POINTERS starts with a pointer to EXCEPTION_RECORD.
  // Record just the exception code, never project contents.
  char message[] = "Unhandled exception 0x00000000\r\n";
  if (info) {
    auto record = *static_cast<D **>(info);
    if (record)
      for (int i = 0; i < 8; i++)
        message[29 - i] = "0123456789ABCDEF"[(*record >> (4 * i)) & 15];
  }
  trace(message);
  return 0;
}
static void file(bool save) {
  if (play)
    return;
  if (!save && !confirmDiscard())
    return;
  wchar_t path[1024] = {};
  OFN o = {};
  o.size = sizeof(o);
  o.owner = wnd;
  o.filter = L"NOVA Native Scene (*.bign)\0*.bign\0All files\0*.*\0";
  o.file = path;
  o.maxFile = 1024;
  o.defExt = L"bign";
  o.flags = 0x80000 | 0x800 | (save ? 2 : 0x1000);
  if (!(save ? GetSaveFileNameW(&o) : GetOpenFileNameW(&o)))
    return;
  static WinProject project;
  project.assets = &assets;
  project.path = path;
  if (save) {
    SaveResult result = saveScene(project, scene, 1 + assets.count);
    if (result != SaveResult::ok) {
      const char *errors[] = {"ok",
                              "invalid scene",
                              "temporary file creation failed",
                              "short or failed write",
                              "flush failed",
                              "close failed",
                              "rename failed"};
      trace("Save error: ");
      trace(errors[(unsigned)result]);
      trace("\r\n");
      MessageBoxW(wnd,
                  result == SaveResult::invalid
                      ? L"Scene values are outside the BIG8 limits."
                      : L"Save failed. Check disk space and file permissions. "
                        L"See the session log.",
                  L"NOVA ENGINE", 0x10);
      return;
    }
    trace("Scene saved\r\n");
  } else {
    if (!loadScene(project, scene, loaded, 1 + MaxMeshes)) {
      trace("Scene read or validation failed\r\n");
      MessageBoxW(wnd, L"Invalid native scene or file I/O error.",
                  L"NOVA ENGINE", 0x10);
      return;
    }
    history.clear();
    trace("Scene opened\r\n");
  }
  dirty = false;
  status();
  InvalidateRect(wnd, nullptr, 0);
}
#ifdef NOVA_JOLT_EDITOR
static void stopJolt(){
 if(joltActive){novaJoltStop();joltActive=false;trace("Jolt session stopped\r\n");}
}
static bool startJolt(){
 if(!preferJolt)return false;
 if(!novaJoltStart(&scene)){trace("Jolt initialization failed; native fallback\r\n");return false;}
 trace("Jolt session started\r\n");return true;
}
#endif
static void toggle() {
  paused = false;
  if (play && game.active) {
    game = {};
    gameInput = {};
    yaw = cameraBefore[0];
    pitch = cameraBefore[1];
    zoom = cameraBefore[2];
    panx = cameraBefore[3];
    panz = cameraBefore[4];
    showGrid = gridBefore;
  }
  if (!play) {
    saved = scene;
    resetPhysics(physics, scene);
    play = true;
#ifdef NOVA_JOLT_EDITOR
    joltActive=!animationPreview&&!rigPreview&&!importedPreview&&startJolt();
#endif
    lastTick = GetTickCount64();
    simulationClock.reset();
    if (!SetTimer(wnd, 1, 33, nullptr)) {
      play = false;
      animationPreview=false;rigPreview=false;importedPreview=false;
#ifdef NOVA_JOLT_EDITOR
      stopJolt();
#endif
      scene = saved;
      MessageBoxW(wnd, L"Could not start simulation timer.", L"NOVA ENGINE",
                  0x10);
    }
  } else {
    KillTimer(wnd, 1);
#ifdef NOVA_JOLT_EDITOR
    stopJolt();
#endif
    scene = saved;
    play = false;
    animationPreview=false;rigPreview=false;importedPreview=false;importedTime=0;demoRig.rest();
    simulationClock.reset();
  }
  status();
  InvalidateRect(wnd, nullptr, 0);
}
static void launchGame() {
  if (play)
    return;
  cameraBefore[0] = yaw;
  cameraBefore[1] = pitch;
  cameraBefore[2] = zoom;
  cameraBefore[3] = panx;
  cameraBefore[4] = panz;
  gridBefore = showGrid;
  toggle();
  if (!play)
    return;
#ifdef NOVA_JOLT_EDITOR
  stopJolt(); // Crystal Quest remains on the existing sensor-aware solver.
#endif
  startGame(game, scene, physics);
  gameInput = {};
  yaw = 0;
  pitch = 48;
  zoom = 14;
  panx = 0;
  panz = 0;
  showGrid = true;
  InvalidateRect(wnd, nullptr, 0);
}
static void checkUpdates() {
  if (play) {
    MessageBoxW(wnd, L"Stop Play before checking for updates.",
                L"NOVA ENGINE Updates", 0x40);
    return;
  }
  if (updateProcess) {
    D code = 0;
    if (GetExitCodeProcess(updateProcess, &code) && code == 259) {
      MessageBoxW(wnd, L"The update window is already open.",
                  L"NOVA ENGINE Updates", 0x40);
      return;
    }
    CloseHandle(updateProcess);
    updateProcess = nullptr;
  }
  wchar_t app[1024] = {};
  D n = GetSystemDirectoryW(app, 900);
  if (!n || n >= 900) {
    MessageBoxW(wnd, L"Cannot find Windows PowerShell.", L"NOVA ENGINE Updates",
                0x10);
    return;
  }
  const wchar_t *tail = L"\\WindowsPowerShell\\v1.0\\powershell.exe";
  for (U i = 0; tail[i]; i++)
    app[n++] = tail[i];
  app[n] = 0;
  // Encode a UTF-16LE script as Base64, avoiding multiline command-line
  // quoting.
  static wchar_t source[12000];
  U count = 0;
  auto addSource = [&](P t) {
    while (*t && count < 11999)
      source[count++] = *t++;
  };
  addSource(L"$enginePid=");
  D pid = GetCurrentProcessId();
  wchar_t digits[16];
  int k = 0;
  do {
    digits[k++] = wchar_t(L'0' + pid % 10);
    pid /= 10;
  } while (pid);
  while (k)
    source[count++] = digits[--k];
  addSource(L"; ");
  addSource(updateScript);
  if (count >= 11999) {
    MessageBoxW(wnd, L"Update script too large.", L"NOVA ENGINE Updates", 0x10);
    return;
  }
  U pos = 0;
  auto append = [&](P t) {
    while (*t && pos < 32765)
      updateCommand[pos++] = *t++;
  };
  append(L"\"");
  append(app);
  append(L"\" -NoLogo -NoProfile -STA -WindowStyle Hidden -EncodedCommand ");
  const wchar_t *alphabet =
      L"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  U total = count * 2;
  if (pos + ((total + 2) / 3) * 4 >= 32765) {
    MessageBoxW(wnd, L"Update command too large.", L"NOVA ENGINE Updates", 0x10);
    return;
  }
  auto byteAt = [&](U i) -> U {
    return i < total ? (U(source[i / 2]) >> (8 * (i % 2))) & 255 : 0;
  };
  for (U i = 0; i < total; i += 3) {
    U v = (byteAt(i) << 16) | (byteAt(i + 1) << 8) | byteAt(i + 2);
    updateCommand[pos++] = alphabet[(v >> 18) & 63];
    updateCommand[pos++] = alphabet[(v >> 12) & 63];
    updateCommand[pos++] = i + 1 < total ? alphabet[(v >> 6) & 63] : L'=';
    updateCommand[pos++] = i + 2 < total ? alphabet[v & 63] : L'=';
  }
  updateCommand[pos] = 0;
  Startup st = {};
  st.cb = sizeof(st);
  ProcessInfo pi = {};
  if (!CreateProcessW(app, updateCommand, nullptr, nullptr, 0, 0x08000000,
                      nullptr, nullptr, &st, &pi)) {
    MessageBoxW(wnd, L"Could not open Update Center.", L"NOVA ENGINE Updates",
                0x10);
    return;
  }
  CloseHandle(pi.thread);
  updateProcess = pi.process;
}
static void chooseMaterial() {
  if (play || !scene.count)
    return;
  static D custom[16] = {};
  Object &o = scene.obj[scene.selected];
  CC cc = {};
  cc.size = sizeof(cc);
  cc.owner = wnd;
  cc.result = color24(o.r, o.g, o.b);
  cc.custom = custom;
  cc.flags = 3;
  if (ChooseColorW(&cc) && cc.result != color24(o.r, o.g, o.b)) {
    history.record(scene);
    applyColor(o, cc.result);
    dirty = true;
    status();
    InvalidateRect(wnd, nullptr, 0);
  }
}
static void assetCommand(U);
static void cmd(U id) {
  if(id>=161&&id<=164){
    if(id==163){if(importedPreview&&play){toggle();trace("Imported rig preview stopped\r\n");}return;}
    if(play)return;
    if(id==161){if(importRigDialog()){importedVisible=true;rigVisible=false;skinVisible=false;importedTime=0;lastAction=L"glTF skeleton and animation imported";}}
    else if(id==162&&importedVisible){importedTime=0;importedPreview=true;toggle();if(play)trace("Imported rig preview started\r\n");}
    else if(id==164){importedVisible=false;importedTime=0;}
    InvalidateRect(wnd,nullptr,0);return;
  }
  if(id>=158&&id<=160){
    if(!rigVisible||(play&&!rigPreview))return;
    Motion next=static_cast<Motion>(id-158);
    if(rigPreview){
      if(!locomotion.request(demoRig,next))return;
      trace(next==Motion::idle?"Motion idle requested\r\n":next==Motion::walk?"Motion walk requested\r\n":"Motion run requested\r\n");
    }else selectedMotion=next;
    InvalidateRect(wnd,nullptr,0);return;
  }
  if(id==157){
    if(play||!rigVisible)return;
    skinVisible=!skinVisible;
    lastAction=skinVisible?L"Weighted demo mesh visible":L"Weighted demo mesh hidden";
    InvalidateRect(wnd,nullptr,0);return;
  }
  if(id>=152&&id<=155){
    if(id==154){if(rigPreview&&play){toggle();trace("Skeleton preview restored scene\r\n");}return;}
    if(play)return;
    if(id==152){
      demoRig.humanoid();rigVisible=true;importedVisible=false;skinVisible=demoSkin.generate(demoRig);
      lastAction=L"Humanoid demo rig / weighted mesh";
      trace("Skeleton demo created\r\n");if(skinVisible)trace("Skin mesh generated\r\n");
    }
    else if(id==153&&rigVisible){
      if(!locomotion.reset(demoRig,selectedMotion))return;
      rigPreview=true;toggle();if(play)trace("Skeleton preview started\r\n");
    }
    else if(id==155){rigVisible=false;skinVisible=false;demoRig.rest();}
    InvalidateRect(wnd,nullptr,0);return;
  }
  if(id==150||id==151){if(!play)animationFile(id==150);return;}
  if(id>=91&&id<=99){
    if(id==99){if(animationPreview&&play){toggle();trace("Animation preview restored scene\r\n");}return;}
    if(id==97){animationClip.loop=!animationClip.loop;InvalidateRect(wnd,nullptr,0);return;}
    if(play)return;
    if(id>=91&&id<=95){
      if(scene.count&&animationClip.capture(id-91,scene.obj[scene.selected])){
        lastAction=L"Animation key captured";trace("Animation key captured\r\n");
      }
    }else if(id==98){animationClip.clear();lastAction=L"Animation clip cleared";}
    else if(id==96&&scene.count&&animationClip.ready()){
      animationTarget=scene.selected;animationClip.frame=0;animationPreview=true;
      toggle();
      if(play){animationClip.sample(0,scene.obj[animationTarget]);trace("Animation preview started\r\n");}
      else animationPreview=false;
    }
    InvalidateRect(wnd,nullptr,0);return;
  }
#ifdef NOVA_JOLT_EDITOR
  if(id==88||id==89){
    if(play)return;
    preferJolt=id==88;
    lastAction=preferJolt?L"Jolt experimental / next Play":L"Native physics / next Play";
    trace(preferJolt?"Jolt selected\r\n":"Native physics selected\r\n");
    InvalidateRect(wnd,nullptr,0);return;
  }
#endif
  if(id==86||id==87){
    if(play)return;
    if(id==87){
      novaGpu::importedWidth=novaGpu::importedHeight=0;novaGpu::importedDirty=true;
      InvalidateRect(wnd,nullptr,0);return;
    }
    static wchar_t path[1024];path[0]=0;
    OFN o={};o.size=sizeof(o);o.owner=wnd;o.file=path;o.maxFile=1024;
    o.filter=L"PNG or JPEG (*.png;*.jpg;*.jpeg)\0*.png;*.jpg;*.jpeg\0";o.flags=0x80000|0x1000|0x800|8;
    if(!GetOpenFileNameW(&o))return;
    static unsigned char scratch[novaTexture::maxBytes];
    U width=0,height=0;
    if(!novaTexture::decode(path,scratch,sizeof(scratch),width,height)){
      trace("Texture import rejected\r\n");
      MessageBoxW(wnd,L"Use a valid PNG or JPEG up to 1024 x 1024 and 16 MiB.",L"NOVA ENGINE | Texture preview",0x10);return;
    }
    memcpy(novaGpu::importedPixels,scratch,novaTexture::bytes(width,height));
    novaGpu::importedWidth=width;novaGpu::importedHeight=height;novaGpu::importedDirty=true;
    materialMode=3;
    trace("Texture decoded to RGBA\r\n");InvalidateRect(wnd,nullptr,0);return;
  }
  if(id>=81&&id<=85){
    if(!play&&scene.count&&scene.obj[scene.selected].material!=id-81){
      history.record(scene);scene.obj[scene.selected].material=id-81;
      dirty=true;materialMode=0;status();
    }
    InvalidateRect(wnd,nullptr,0);return;
  }
  if(id>=76&&id<=80){
    materialMode=id-76;
    InvalidateRect(wnd,nullptr,0);return;
  }
  if(id>=73&&id<=75){
    novaGpu::backend.release();gpuMode=id-73;gpuUsed=false;
    InvalidateRect(wnd,nullptr,0);return;
  }
  if (id >= 66 && id <= 69) {
    assetCommand(id);
    return;
  }
  if (id == 65) {
    launchGame();
    return;
  }
  if (game.active && id >= 32 && id <= 43)
    return;
  if (id >= 32 && id <= 43) {
    if (id == 32)
      physicsSettings.gravity = 9.81f;
    else if (id == 33)
      physicsSettings.gravity = 1.62f;
    else if (id == 34)
      physicsSettings.gravity = 0;
    else if (id == 35)
      physicsSettings.friction = 0;
    else if (id == 36)
      physicsSettings.friction = 5;
    else if (id == 37)
      physicsSettings.friction = 12;
    else if (id == 38)
      physicsSettings.bounce = 0;
    else if (id == 39)
      physicsSettings.bounce = .4f;
    else if (id == 40)
      physicsSettings.bounce = .8f;
    else {
      unsigned axis=id==41?0:id==42?2:1;
      float speed=id==43?5.f:4.f;
      bool pushed=false;
      if(play&&scene.count){
#ifdef NOVA_JOLT_EDITOR
        if(joltActive){pushed=novaJoltKick(scene.selected,axis,speed);if(pushed)trace("Jolt editor impulse accepted\r\n");}
        else
#endif
        pushed=pushBody(physics,scene,scene.selected,axis,speed);
      }
      if(!pushed)
        MessageBoxW(
            wnd,
            L"Select a dynamic body, enter Play, then use the test impulse.",
            L"NOVA ENGINE Physics", 0x40);
    }
    InvalidateRect(wnd, nullptr, 0);
    return;
  }
  if (id >= 27 && id <= 31) {
    if (id <= 29)
      lightMode = id - 27;
    else if (id == 30)
      showShadows = !showShadows;
    else
      showGrid = !showGrid;
    InvalidateRect(wnd, nullptr, 0);
    return;
  }
  if (id == 17) {
    chooseMaterial();
    return;
  }
  if (id == 18) {
    checkUpdates();
    return;
  }
  if (id == 1) {
    MessageBoxW(
        wnd,
        L"Native editor (separate from V7). Use toolbar, scene hierarchy and "
        L"inspector. Drag viewport to orbit; click objects to select. UI tick "
        L"must increase once per second.\nLog: "
        L"%TEMP%\\" NOVA_LOG_W L"\nA/B: add cube/diamond | Tab: select | "
        L"Delete: remove\nArrows: move X/Z | PgUp/PgDn: Y | R: rotate | +/-: "
        L"scale\nD: toggle gravity | C: change color | Ctrl+S/O: "
        L"save/open\nW/S: tilt, Q/E: orbit | wheel: zoom | P: play/stop | Esc: "
        L"stop\nNative .bign scenes are not compatible with .big.json yet.",
        L"NOVA ENGINE V" NOVA_VERSION_W, 0x40);
    return;
  }
  if (id == 2) {
    toggle();
    return;
  }
  if (play)
    return;
  if (id == 19 || id == 20) {
    if (id == 19 ? history.back(scene) : history.forward(scene))
      dirty = true;
  } else if (id == 21) {
    if (scene.count && fits(scene, assets, scene.obj[scene.selected].kind)) {
      history.record(scene);
      duplicateObject(scene);
      dirty = true;
    }
  } else if (id >= 22 && id <= 26) {
    if (id == 25)
      snapMode = !snapMode;
    else
      gizmoMode = id == 26 ? 3 : id - 22;
  } else if (id == 3) {
    if (confirmDiscard()) {
      history.record(scene);
      demo(scene);
      dirty = true;
    }
  } else if (id == 4) {
    file(true);
    return;
  } else if (id == 5) {
    file(false);
    return;
  } else if (id == 6) {
    if (scene.count < 128) {
      history.record(scene);
      if (add(scene, 0))
        dirty = true;
    }
  } else if (id == 7) {
    if (scene.count < 128) {
      history.record(scene);
      if (add(scene, 1))
        dirty = true;
    }
  } else if (id == 8) {
    if (scene.count) {
      history.record(scene);
      erase(scene);
      dirty = true;
    }
  } else if (id == 9) {
    if (scene.count)
      scene.selected = (scene.selected + 1) % scene.count;
  } else if (id == 10) {
    if (scene.count) {
      history.record(scene);
      scene.obj[scene.selected].dynamic ^= 1;
      dirty = true;
    }
  } else if (id == 11) {
    if (confirmDiscard()) {
      history.record(scene);
      scene.count = scene.selected = 0;
      dirty = true;
    }
  }
  status();
  InvalidateRect(wnd, nullptr, 0);
}

#include "editor.h"
static L proc(H h, U m, W w, L l) {
  switch (m) {
  case 0x318: { // WM_PRINTCLIENT, for native window capture and accessibility
    Rect r = {};
    GetClientRect(h, &r);
    if (w)
      paintEditor((H)w, r.right, r.bottom);
    return 0;
  }
  case 0x7b: {
    if (play)
      return 0;
    Point pt{(short)l, (short)(l >> 16)};
    if (l == -1)
      GetCursorPos(&pt);
    H pop = CreatePopupMenu();
    if (!pop)
      return 0;
    AppendMenuW(pop, 0, 66, L"Import OBJ / GLB / glTF...");
    AppendMenuW(pop, 0, 6, L"Add cube");
    AppendMenuW(pop, 0, 7, L"Add diamond");
    if (scene.count) {
      AppendMenuW(pop, 0, 17, L"Material color...");
      if (fits(scene, assets, scene.obj[scene.selected].kind))
        AppendMenuW(pop, 0, 21, L"Duplicate selection");
      AppendMenuW(pop, 0, 8, L"Delete selection");
    }
    U choice = TrackPopupMenu(pop, 0x102, pt.x, pt.y, 0, h, nullptr);
    DestroyMenu(pop);
    editing = -1;
    if (choice)
      cmd(choice);
    return 0;
  }
  case 0x111:
    editing = -1;
    searchFocus = 0;
    cmd(U(w) & 65535);
    return 0;
  case 0x113:
    if (w == 2) {
      heartbeat++;
      status();
      if (contentTab == 3 && !play)
        InvalidateRect(h, nullptr, 0);
      if (contentTab == 3)
        logPerf();
      if (heartbeat == 1)
        trace("first UI heartbeat\r\n");
      return 0;
    }
    if (w == 1 && play && !paused) {
      W now = GetTickCount64(), elapsed = now - lastTick;
      lastTick = now;
      if(importedPreview){
        unsigned ticks=simulationClock.advance(elapsed);
        if(ticks){importedTime+=ticks/60.f;while(importedTime>importedRig.duration)importedTime-=importedRig.duration;
          static bool logged=false;if(!logged){trace("Imported rig animation tick passed\r\n");logged=true;}}
      }else if(rigPreview){
        unsigned ticks=simulationClock.advance(elapsed);
        if(ticks){
          unsigned beforeBlend=locomotion.elapsed;
          if(!locomotion.advance(demoRig,ticks)){toggle();}
          else if(beforeBlend<MotionController::blendTicks&&locomotion.elapsed==MotionController::blendTicks){
            trace("Motion blend completed\r\n");
          }
          else {static bool firstRigTick=true;if(firstRigTick){trace("Skeleton preview tick passed\r\n");firstRigTick=false;}}
        }
      }else if(animationPreview){
        unsigned ticks=simulationClock.advance(elapsed);
        if(ticks&&animationTarget<scene.count){
          animationClip.advance(ticks);animationClip.sample(animationClip.frame,scene.obj[animationTarget]);
          static bool firstAnimationTick=true;
          if(firstAnimationTick){trace("Animation preview tick passed\r\n");firstAnimationTick=false;}
        }
      } else if (game.active) {
        unsigned ticks = simulationClock.advance(elapsed);
        for (unsigned i = 0; i < ticks; i++)
          gameTick(game, scene, physics, gameInput);
        panx = scene.obj[0].x;
        panz = scene.obj[0].z;
      } else {
#ifdef NOVA_JOLT_EDITOR
        if(joltActive){
          unsigned ticks=simulationClock.advance(elapsed);
          for(unsigned i=0;i<ticks;i++){
            if(!novaJoltStep(&scene,physicsSettings.gravity,physicsSettings.friction,physicsSettings.bounce)){
              trace("Jolt step failed; restored edit scene\r\n");preferJolt=false;toggle();break;
            }
            if(i==0){static bool logged=false;if(!logged){trace("Jolt editor simulation step passed\r\n");logged=true;}}
          }
        } else
#endif
        simulationClock.simulate(physics,scene,physicsSettings,elapsed);
      }
      InvalidateRect(h, nullptr, 0);
    }
    return 0;
  case 0xF: {
    static bool first = true;
    bool record = first;
    first = false;
    if (record)
      trace("first paint enter\r\n");
    Paint ps = {};
    H paint = BeginPaint(h, &ps);
    Rect r = {};
    GetClientRect(h, &r);
    if (paint) {
      L before = stamp();
      paintEditor(paint, r.right, r.bottom);
      stats.end(before);
    }
    EndPaint(h, &ps);
    if (record)
      trace("first paint exit\r\n");
    return 0;
  }
  case 0x20:
    if ((U(l) & 65535) == 1 && arrow) {
      SetCursor(arrow);
      return 1;
    }
    break;
  case 5:
    InvalidateRect(h, nullptr, 0);
    return 0;
  case 0x14:
    return 1;
  case 0x8:
    gameInput = {};
    return 0;
  case 0x201: {
    editing = -1;
    int x = (short)(l & 65535), y = (short)(l >> 16);
    SetFocus(h);
    if (x >= uiLayout.left.w - 3 && x <= uiLayout.left.w + 3 &&
        y > uiLayout.top.h && y < uiLayout.bottom.y) {
      resizeDock = 1;
      SetCapture(h);
      return 0;
    }
    if (x >= uiLayout.right.x - 3 && x <= uiLayout.right.x + 3 &&
        y > uiLayout.top.h && y < uiLayout.right.y+uiLayout.right.h) {
      resizeDock = 2;
      SetCapture(h);
      return 0;
    }
    if (y >= uiLayout.bottom.y - 3 && y <= uiLayout.bottom.y + 3 &&
        x < uiLayout.bottom.w) {
      resizeDock = 3;
      SetCapture(h);
      return 0;
    }
    for (int i = hitCount - 1; i >= 0; i--)
      if (contains(hits[i].r, x, y)) {
        if (hits[i].enabled) {
          if (hits[i].id >= 300 && hits[i].id < 310) {
            assetDrag = int(hits[i].id - 300);
            startX = x;
            startY = y;
            searchFocus = 0;
            SetCapture(h);
          } else
            uiAction(hits[i].id);
        }
        return 0;
      }
    searchFocus = 0;
    if (game.active)
      return 0;
    if (contains(uiLayout.view, x, y)) {
      if (startGizmo(x, y))
        return 0;
      dragging = true;
      moved = false;
      startX = lastX = x;
      startY = lastY = y;
      SetCapture(h);
    }
    return 0;
  }
  case 0x200:
    if (resizeDock) {
      Rect r = {};
      GetClientRect(h, &r);
      int x = (short)(l & 65535), y = (short)(l >> 16);
      if (resizeDock == 1)
        dockLeft = clampInt(x, 100, 420);
      else if (resizeDock == 2)
        dockRight = clampInt(r.right - x, 130, 480);
      else
        dockBottom = clampInt(r.bottom - y - 22, 72, 420);
      InvalidateRect(h, nullptr, 0);
      return 0;
    }
    if (assetDrag >= 0)
      return 0;
    if (dragAxis >= 0) {
      float dx = float((short)(l & 65535) - startX),
            dy = float((short)(l >> 16) - startY);
      float f =
          (dx * dragDX + dy * dragDY) / (dragDX * dragDX + dragDY * dragDY);
      if (!dragRecorded && ab(f) > .025f) {
        history.record(scene);
        dragRecorded = true;
      }
      if (dragRecorded && scene.count) {
        dragTransform(scene.obj[scene.selected], dragStart, gizmoMode,
                      (U)dragAxis,
                      f * (gizmoMode == 2   ? 90.f
                           : gizmoMode == 3 ? 1.f
                                            : dragScale),
                      snapMode);
        dirty = true;
        status();
        InvalidateRect(h, nullptr, 0);
      }
      return 0;
    }
    if (dragging) {
      int x = (short)(l & 65535), y = (short)(l >> 16);
      if (ab(float(x - startX)) + ab(float(y - startY)) > 4)
        moved = true;
      if (moved) {
        yaw += (x - lastX) * .35f;
        while (yaw > 360)
          yaw -= 360;
        while (yaw < 0)
          yaw += 360;
        pitch = bounded(pitch + (y - lastY) * .35f, 5, 80);
        InvalidateRect(h, nullptr, 0);
      }
      lastX = x;
      lastY = y;
    }
    return 0;
  case 0x202:
    if (resizeDock) {
      resizeDock = 0;
      ReleaseCapture();
      return 0;
    }
    if (assetDrag >= 0) {
      int kind = assetDrag;
      assetDrag = -1;
      ReleaseCapture();
      int x = (short)(l & 65535), y = (short)(l >> 16);
      if (!play && fits(scene, assets, kind)) {
        bool drop = contains(uiLayout.view, x, y);
        bool click = ab(float(x - startX)) + ab(float(y - startY)) < 8;
        if (drop || click) {
          Vec pos = {};
          auto v = uiLayout.view;
          Camera c = makeCamera(v.w, v.h, yaw, pitch, zoom, panx, panz);
          if (!drop || groundPick(c, float(x - v.x), float(y - v.y), pos)) {
            history.record(scene);
            instantiate(scene, assets, kind);
            if (drop) {
              scene.obj[scene.selected].x = pos.x;
              scene.obj[scene.selected].z = pos.z;
              scene.obj[scene.selected].y = scene.obj[scene.selected].sy * .5f;
            }
            dirty = true;
            lastAction = L"Placed asset";
            status();
            InvalidateRect(h, nullptr, 0);
          }
        }
      }
      return 0;
    }
    if (dragAxis >= 0) {
      dragAxis = -1;
      ReleaseCapture();
      return 0;
    }
    if (dragging) {
      dragging = false;
      ReleaseCapture();
      if (!moved && !play)
        selectAt((short)(l & 65535), (short)(l >> 16));
    }
    return 0;
  case 0x215:
    dragging = false;
    dragAxis = -1;
    resizeDock = 0;
    assetDrag = -1;
    return 0;
  case 0x20A:
    if (game.active)
      return 0;
    if (searchFocus == 1) {
      scrollIndex += ((short)(w >> 16) > 0 ? -1 : 1);
      InvalidateRect(h, nullptr, 0);
      return 0;
    }
    zoom += ((short)(w >> 16) > 0 ? -1.f : 1.f);
    if (zoom < 3)
      zoom = 3;
    if (zoom > 70)
      zoom = 70;
    InvalidateRect(h, nullptr, 0);
    return 0;
  case 0x102:
    if (editing >= 0) {
      typeField(w);
      InvalidateRect(h, nullptr, 0);
      return 0;
    }
    if (searchFocus) {
      if (w == 13 || w == 27)
        searchFocus = 0;
      else
        appendSearch(searchFocus == 1 ? sceneSearch : assetSearch, 48,
                     (wchar_t)w);
      if (searchFocus == 1)
        scrollIndex = 0;
      InvalidateRect(h, nullptr, 0);
    }
    return 0;
  case 0x101:
    if (game.active) {
      if (w == 'A' || w == 37)
        gameInput.left = false;
      if (w == 'D' || w == 39)
        gameInput.right = false;
      if (w == 'W' || w == 38)
        gameInput.forward = false;
      if (w == 'S' || w == 40)
        gameInput.back = false;
      if (w == 32)
        gameInput.jump = false;
    }
    return 0;
  case 0x100: {
    if (editing >= 0)
      return 0;
    if (game.active) {
      if (w == 27) {
        toggle();
        return 0;
      }
      if (w == 'A' || w == 37)
        gameInput.left = true;
      if (w == 'D' || w == 39)
        gameInput.right = true;
      if (w == 'W' || w == 38)
        gameInput.forward = true;
      if (w == 'S' || w == 40)
        gameInput.back = true;
      if (w == 32)
        gameInput.jump = true;
      return 0;
    }
    if (searchFocus) {
      if (w == 27 || w == 13) {
        searchFocus = 0;
        InvalidateRect(h, nullptr, 0);
      }
      return 0;
    }
    if (w == 0x70) {
      cmd(1);
      return 0;
    }
    if (w == 'P') {
      cmd(2);
      return 0;
    }
    if (w == 27 && play) {
      toggle();
      return 0;
    }
    if (w == 'W')
      pitch += 3;
    if (w == 'S' && !(GetKeyState(17) & 0x8000))
      pitch -= 3;
    if (w == 'Q')
      yaw -= 4;
    if (w == 'E')
      yaw += 4;
    if (yaw > 360)
      yaw -= 360;
    if (yaw < 0)
      yaw += 360;
    if (pitch > 80)
      pitch = 80;
    if (pitch < 5)
      pitch = 5;
    InvalidateRect(h, nullptr, 0);
    if (play)
      return 0;
    if (GetKeyState(17) & 0x8000) {
      if (w == 'S')
        file(true);
      if (w == 'O')
        file(false);
      if (w == 'Z')
        cmd(19);
      if (w == 'Y')
        cmd(20);
      if (w == 'D')
        cmd(21);
      return 0;
    }
    if (w == 'A') {
      cmd(6);
      return 0;
    }
    if (w == 'B') {
      cmd(7);
      return 0;
    }
    if (w == 9) {
      cmd(9);
      return 0;
    }
    if (w == 46) {
      cmd(8);
      return 0;
    }
    if (w == 'D') {
      cmd(10);
      return 0;
    }
    if (scene.count) {
      Object &o = scene.obj[scene.selected];
      Object before = o;
      bool change = true;
      switch (w) {
      case 37:
        o.x -= .25f;
        break;
      case 39:
        o.x += .25f;
        break;
      case 38:
        o.z -= .25f;
        break;
      case 40:
        o.z += .25f;
        break;
      case 33:
        o.y += .25f;
        break;
      case 34:
        o.y -= .25f;
        break;
      case 'R':
        o.angle += 15;
        if (o.angle >= 360)
          o.angle -= 360;
        break;
      case 'C': {
        float t = o.r;
        o.r = o.g;
        o.g = o.b;
        o.b = t;
        break;
      }
      case 187:
      case 107:
        if (o.sx < 25 && o.sy < 25 && o.sz < 25) {
          o.sx *= 1.1f;
          o.sy *= 1.1f;
          o.sz *= 1.1f;
        }
        break;
      case 189:
      case 109:
        if (o.sx > .12f && o.sy > .12f && o.sz > .12f) {
          o.sx /= 1.1f;
          o.sy /= 1.1f;
          o.sz /= 1.1f;
        }
        break;
      default:
        change = false;
      }
      if (change) {
        Object after = o;
        o = before;
        history.record(scene);
        o = after;
        if (o.x > 1000)
          o.x = 1000;
        if (o.x < -1000)
          o.x = -1000;
        if (o.y > 1000)
          o.y = 1000;
        if (o.y < -1000)
          o.y = -1000;
        if (o.z > 1000)
          o.z = 1000;
        if (o.z < -1000)
          o.z = -1000;
        dirty = true;
        status();
      }
    }
    return 0;
  }
  case 0x10:
    if (play)
      toggle();
    if (confirmDiscard())
      DestroyWindow(h);
    return 0;
  case 2:
#ifdef NOVA_JOLT_EDITOR
    stopJolt();
#endif
    novaGpu::backend.release();
    surface.release();
    if (uiFont)
      DeleteObject(uiFont);
    if (updateProcess) {
      CloseHandle(updateProcess);
      updateProcess = nullptr;
    }
    KillTimer(h, 1);
    KillTimer(h, 2);
    trace("window destroyed\r\n");
    ready = false;
    PostQuitMessage(0);
    return 0;
  }
  return DefWindowProcW(h, m, w, l);
}
extern "C" void entry() {
  stats.begin();
  uiFont = CreateFontW(-13, 0, 0, 0, 400, 0, 0, 0, 1, 0, 0, 5, 0, L"Segoe UI");
  SetUnhandledExceptionFilter(reportCrash);
  trace("--- V" NOVA_VERSION " startup ---\r\n");
  Msg msg = {};
  PeekMessageW(&msg, nullptr, 0, 0, 0);
  H inst = GetModuleHandleW(nullptr);
  WC c = {};
  c.style = 0;
  c.proc = proc;
  c.inst = inst;
  c.icon = LoadIconW(inst, (P)1);
  arrow = LoadCursorW(nullptr, (P)32512);
  c.cursor = arrow;
  c.name = L"BigNative8";
  if (!RegisterClassW(&c))
    ExitProcess(1);
  H menu = CreateMenu(), f = CreatePopupMenu(), s = CreatePopupMenu();
  AppendMenuW(f, 0, 66, L"Import OBJ / GLB / glTF...");
  AppendMenuW(f, 0, 67, L"Harbor district");
  AppendMenuW(f, 0, 11, L"New empty scene");
  AppendMenuW(f, 0, 3, L"Demo scene");
  AppendMenuW(f, 0, 5, L"Open native scene\tCtrl+O");
  AppendMenuW(f, 0, 4, L"Save native scene\tCtrl+S");
  AppendMenuW(menu, 0x10, (W)f, L"File");
  AppendMenuW(s, 0, 6, L"Add cube\tA");
  AppendMenuW(s, 0, 7, L"Add diamond\tB");
  AppendMenuW(s, 0, 9, L"Select next\tTab");
  AppendMenuW(s, 0, 8, L"Delete\tDel");
  AppendMenuW(s, 0, 10, L"Toggle gravity\tD");
  AppendMenuW(menu, 0x10, (W)s, L"Scene");
  H edit = CreatePopupMenu();
  AppendMenuW(edit, 0, 69, L"Reset dock layout");
  AppendMenuW(edit, 0, 19, L"Undo\tCtrl+Z");
  AppendMenuW(edit, 0, 20, L"Redo\tCtrl+Y");
  AppendMenuW(edit, 0, 21, L"Duplicate\tCtrl+D");
  AppendMenuW(edit, 0, 22, L"Orbit tool");
  AppendMenuW(edit, 0, 23, L"Move tool");
  AppendMenuW(edit, 0, 24, L"Rotate Y tool");
  AppendMenuW(edit, 0, 26, L"Scale tool");
  AppendMenuW(edit, 0, 25, L"Toggle snapping");
  AppendMenuW(menu, 0x10, (W)edit, L"Edit");
  H graphics = CreatePopupMenu();
  AppendMenuW(graphics, 0, 68, L"Graphics diagnostics");
  AppendMenuW(graphics, 0, 74, L"Direct3D 11 hardware (experimental)");
  AppendMenuW(graphics, 0, 73, L"CPU renderer");
  AppendMenuW(graphics, 0, 75, L"D3D11 WARP (software test)");
  AppendMenuW(graphics, 0, 27, L"Studio lighting");
  AppendMenuW(graphics, 0, 28, L"Daylight");
  AppendMenuW(graphics, 0, 29, L"Sunset lighting");
  AppendMenuW(graphics, 0, 30, L"Toggle ground shadows");
  AppendMenuW(graphics, 0, 31, L"Toggle edit grid");
  AppendMenuW(graphics, 0, 17, L"Material color");
  H materials=CreatePopupMenu();
  AppendMenuW(materials,0,76,L"Use object materials (no override)");
  AppendMenuW(materials,0,77,L"PBR matte");
  AppendMenuW(materials,0,78,L"PBR polished metal");
  AppendMenuW(materials,0,79,L"PBR checker texture");
  AppendMenuW(materials,0,80,L"PBR rough textured metal");
  AppendMenuW(graphics,0x10,(W)materials,L"Viewport material preview (D3D11)");
  H objectMaterials=CreatePopupMenu();
  AppendMenuW(objectMaterials,0,81,L"Classic flat");
  AppendMenuW(objectMaterials,0,82,L"Matte");
  AppendMenuW(objectMaterials,0,83,L"Polished metal");
  AppendMenuW(objectMaterials,0,84,L"Checker texture");
  AppendMenuW(objectMaterials,0,85,L"Rough textured metal");
  AppendMenuW(graphics,0x10,(W)objectMaterials,L"Assign selected object material");
  AppendMenuW(graphics,0,86,L"Import PNG/JPEG texture preview...");
  AppendMenuW(graphics,0,87,L"Restore built-in checker texture");
  AppendMenuW(menu, 0x10, (W)graphics, L"Graphics");
  H phys = CreatePopupMenu();
#ifdef NOVA_JOLT_EDITOR
  AppendMenuW(phys,0,88,L"Use Jolt (experimental)");
  AppendMenuW(phys,0,89,L"Use native physics");
  AppendMenuW(phys,0x800,0,nullptr);
#endif
  AppendMenuW(phys, 0, 32, L"Gravity: Earth (9.81)");
  AppendMenuW(phys, 0, 33, L"Gravity: Moon (1.62)");
  AppendMenuW(phys, 0, 34, L"Gravity: zero");
  AppendMenuW(phys, 0x800, 0, nullptr);
  AppendMenuW(phys, 0, 35, L"Friction: off");
  AppendMenuW(phys, 0, 36, L"Friction: normal");
  AppendMenuW(phys, 0, 37, L"Friction: high");
  AppendMenuW(phys, 0x800, 0, nullptr);
  AppendMenuW(phys, 0, 38, L"Bounce: off");
  AppendMenuW(phys, 0, 39, L"Bounce: medium");
  AppendMenuW(phys, 0, 40, L"Bounce: high");
  AppendMenuW(phys, 0x800, 0, nullptr);
  AppendMenuW(phys, 0, 41, L"Play test: +X impulse");
  AppendMenuW(phys, 0, 42, L"Play test: +Z impulse");
  AppendMenuW(phys, 0, 43, L"Play test: upward impulse");
  AppendMenuW(menu, 0x10, (W)phys, L"Physics");
  H anim=CreatePopupMenu();
  AppendMenuW(anim,0,91,L"Capture key 0.0 s");
  AppendMenuW(anim,0,92,L"Capture key 0.5 s");
  AppendMenuW(anim,0,93,L"Capture key 1.0 s");
  AppendMenuW(anim,0,94,L"Capture key 1.5 s");
  AppendMenuW(anim,0,95,L"Capture key 2.0 s");
  AppendMenuW(anim,0,96,L"Preview clip");
  AppendMenuW(anim,0,97,L"Toggle loop");
  AppendMenuW(anim,0,99,L"Stop preview");
  AppendMenuW(anim,0,98,L"Clear session clip");
  AppendMenuW(anim,0,150,L"Save clip (.nva)");
  AppendMenuW(anim,0,151,L"Open clip (.nva)");
  AppendMenuW(anim,0x800,0,nullptr);
  AppendMenuW(anim,0,152,L"Create demo skeleton");
  AppendMenuW(anim,0,153,L"Preview locomotion");
  AppendMenuW(anim,0,154,L"Stop skeleton preview");
  AppendMenuW(anim,0,155,L"Hide demo skeleton");
  AppendMenuW(anim,0,157,L"Toggle weighted demo mesh");
  AppendMenuW(anim,0,158,L"Motion: Idle");
  AppendMenuW(anim,0,159,L"Motion: Walk");
  AppendMenuW(anim,0,160,L"Motion: Run");
  AppendMenuW(anim,0,161,L"Import glTF skeleton / animation...");
  AppendMenuW(anim,0,162,L"Preview imported rig");
  AppendMenuW(anim,0,163,L"Stop imported rig");
  AppendMenuW(anim,0,164,L"Hide imported rig");
  AppendMenuW(menu,0x10,(W)anim,L"Animation");
  AppendMenuW(menu, 0, 2, L"Play / Stop\tP");
  AppendMenuW(menu, 0, 65, L"Game Demo - Crystal Quest");
  AppendMenuW(menu, 0, 18, L"Check for Updates");
  AppendMenuW(menu, 0, 1, L"Help\tF1");
  wnd = CreateWindowExW(0, c.name, L"NOVA ENGINE V" NOVA_VERSION_W L" Diagnostic", 0x00CF0000,
                        0x80000000, 0x80000000, 1120, 720, nullptr, menu, inst,
                        nullptr);
  if (!wnd)
    ExitProcess(2);
  trace("window created\r\n");
  demo(scene);
  ready = true;
  SetTimer(wnd, 2, 1000, nullptr);
  ShowWindow(wnd, 3);
  status();
  InvalidateRect(wnd, nullptr, 0);
  trace("message loop enter\r\n");
  while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
    TranslateMessage(&msg);
    DispatchMessageW(&msg);
  }
  trace("message loop exit\r\n");
  ExitProcess(0);
}
