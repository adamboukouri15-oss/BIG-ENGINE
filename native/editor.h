#pragma once
#include "nova_theme.h"
struct Hit {
  Region r;
  U id;
  bool enabled;
};
static int dockLeft = 216, dockRight = 270, dockBottom = 208, resizeDock = 0,
           searchFocus = 0, assetDrag = -1;
static unsigned contentTab = 0, category = 0, inspectorTab = 0;
static wchar_t sceneSearch[48] = {}, assetSearch[48] = {};
static bool rootExpanded = true;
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
// Lightweight rounded fill made of bounded GDI rectangles; no extra UI runtime.
static void roundedFill(H dc,Region a,D c,int radius=novaTheme::radius){
  if(a.w<=0||a.h<=0)return;
  int r=clampInt(radius,0,(a.w<a.h?a.w:a.h)/2);
  if(r<3){rectFill(dc,a,c);return;}
  rectFill(dc,{a.x,a.y+3,a.w,a.h-6},c);
  rectFill(dc,{a.x+3,a.y,a.w-6,1},c);
  rectFill(dc,{a.x+1,a.y+1,a.w-2,2},c);
  rectFill(dc,{a.x+1,a.y+a.h-3,a.w-2,2},c);
  rectFill(dc,{a.x+3,a.y+a.h-1,a.w-6,1},c);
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
  const bool field=id==45||id==54||(id>=200&&id<207);
  D fill=!en?novaTheme::field:active?(id==12?novaTheme::primary:novaTheme::selected):field?novaTheme::field:novaTheme::raised;
  if(field&&active){
    roundedFill(dc,a,novaTheme::accent);
    roundedFill(dc,{a.x+1,a.y+1,a.w-2,a.h-2},novaTheme::field);
  }else roundedFill(dc,a,fill);
  label(dc,{a.x+3,a.y,a.w-6,a.h},t,!en?novaTheme::disabled:active&&id!=12?novaTheme::accent:novaTheme::text,1);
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
  if (!scene.count || play || !gizmoMode || staticModelVisible)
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
static void paintImportedRig(H d){
 if(!importedVisible||game.active)return;
 RigJoint joints[novaGltf::ImportedRig::maxBones];
 if(!importedClips.evaluate(joints,novaGltf::ImportedRig::maxBones))return;
 auto v=uiLayout.view;Camera c=makeCamera(v.w,v.h,yaw,pitch,zoom,panx,panz);
 H pen=SelectObject(d,GetStockObject(19));
 for(unsigned i=0;i<importedRig.bones;i++){
  Vec point=rigAdd(joints[i].point,{panx,1.08f,panz});Screen q;
  if(project(c,cameraPoint(c,point),q))rectFill(d,{int(v.x+q.x-3),int(v.y+q.y-3),7,7},0x8ceac8);
  int parent=importedRig.bone[i].parent;if(parent<0)continue;
  Vec a=cameraPoint(c,rigAdd(joints[parent].point,{panx,1.08f,panz})),b=cameraPoint(c,point);Screen x,y;
  if(clipSegment(a,b)&&project(c,a,x)&&project(c,b,y)){SetDCPenColor(d,0x8ceac8);MoveToEx(d,v.x+x.x,v.y+x.y,nullptr);LineTo(d,v.x+y.x,v.y+y.y);}
 }
 if(pen)SelectObject(d,pen);
 label(d,{v.x+10,v.y+66,v.w-20,20},importedSkin.vertices?L"IMPORTED glTF / weighted mesh":L"IMPORTED glTF RIG / bone preview only",0x8ceac8);
}
static void paintRig(H d){
 if(staticModelVisible&&!play)return;
 if(importedVisible){paintImportedRig(d);return;}
 if(!rigVisible||game.active)return;
 RigJoint joints[Skeleton::maxBones];
 // Stand-alone rig centered near viewport target, not bound to a scene mesh.
 if(!demoRig.evaluate(joints,Skeleton::maxBones,{panx,1.08f,panz},0))return;
 auto v=uiLayout.view;Camera c=makeCamera(v.w,v.h,yaw,pitch,zoom,panx,panz);
 H pen=SelectObject(d,GetStockObject(19));
 for(unsigned i=1;i<demoRig.count;i++){
  Vec a=cameraPoint(c,joints[demoRig.bone[i].parent].point),b=cameraPoint(c,joints[i].point);
  Screen x,y;if(!clipSegment(a,b)||!project(c,a,x)||!project(c,b,y))continue;
  SetDCPenColor(d,0x62d9ff);
  MoveToEx(d,v.x+x.x,v.y+x.y,nullptr);LineTo(d,v.x+y.x,v.y+y.y);
 }
 for(unsigned i=0;i<demoRig.count;i++){
  Screen q;if(project(c,cameraPoint(c,joints[i].point),q))
   rectFill(d,{int(v.x+q.x-3),int(v.y+q.y-3),7,7},i==0?0x60bcff:0xf2e4a8);
 }
 if(pen)SelectObject(d,pen);
 label(d,{v.x+10,v.y+66,v.w-20,20},skinVisible?L"DEMO RIG / CPU skinning / 15 bones":L"DEMO RIG / 15 BONES",0x62d9ff);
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
  uiLayout = layoutFor(w, h, dockLeft, dockRight, dockBottom,focusWorkspace);
  Layout a = uiLayout;
  hitCount = 0;
  H mem = CreateCompatibleDC(target),
    bmp = mem ? CreateCompatibleBitmap(target, w, h) : nullptr;
  H old = bmp ? SelectObject(mem, bmp) : nullptr;
  H d = old ? mem : target;
  H font = SelectObject(d, uiFont ? uiFont : GetStockObject(17));
  SetBkMode(d, 1);
  D bg=novaTheme::bg,panel=novaTheme::panel,edge=novaTheme::border,
    text=novaTheme::text,muted=novaTheme::muted,accent=novaTheme::accent;
  rectFill(d, {0, 0, w, h}, bg);
  rectFill(d, a.top, panel);
  rectFill(d, {0, a.top.h - 1, w, 1}, edge);
  Toolbar bar=toolbarFor(w,h);
  if(bar.stacked){
    roundedFill(d,{12,9,4,20},accent,2);
    label(d,{24,0,124,35},L"NOVA ENGINE",text);
    label(d,{150,0,156,35},L"STUDIO / V" NOVA_VERSION_W L" DEV",muted);
    auto modes=workspaceTabsFor(w,h);
    button(d,modes.tab[0],L"Scene",169,!game.active,!focusWorkspace&&contentTab<3);
    button(d,modes.tab[1],L"Animation",170,!game.active,!focusWorkspace&&(contentTab==4||contentTab==5));
    button(d,modes.tab[2],L"Profiler",171,!game.active,!focusWorkspace&&contentTab==3);
    button(d,modes.tab[3],L"Focus",172,!game.active,focusWorkspace);
    if(w>=1100)label(d,{w-185,0,170,35},play?L"Simulation / Play":L"Native / Windows x64",muted,2);
    rectFill(d,{0,37,w,1},edge);
  }else if(w>=850)label(d,{12,0,126,40},L"NOVA ENGINE",accent);
  const P fileNames[]={L"New",L"Open",L"Save",L"Undo",L"Redo"};
  const U fileIds[]={11,5,4,19,20};
  for(int i=0;i<5;i++)button(d,bar.file[i],fileNames[i],fileIds[i],!play&&(i<3||(i==3?history.nu:history.nr)));
  button(d,bar.play[0],L"Play",12,!play,!play);
  button(d,bar.play[1],paused?L"Resume":L"Pause",44,play,paused);
  button(d,bar.play[2],L"Stop",13,play);
  button(d,bar.district,L"District",67,!play);
  button(d,bar.quest,L"Quest",65,!play);
  button(d,bar.update,L"Update Center",18,!play);
  wchar_t n[16];
  if(!focusWorkspace){
  rectFill(d, a.left, panel);
  rectFill(d, a.right, panel);
  rectFill(d, {a.left.w - 2, a.left.y, 2, a.left.h}, edge);
  rectFill(d, {a.right.x, a.right.y, 2, a.right.h}, edge);
  label(d, {12, a.left.y + 4, a.left.w - 90, 24},L"OUTLINER",muted);
  wchar_t countLabel[32];uintText(countLabel,scene.count);strAppend(countLabel,L" objects");
  label(d,{a.left.w-85,a.left.y+4,74,24},countLabel,muted,2);
  button(d, {6, a.left.y + 29, a.left.w - 12, 24},
         *sceneSearch ? sceneSearch : L"Search objects...", 45, true,
         searchFocus == 1);
  button(d, {6, a.left.y + 58, a.left.w - 12, 23},
         rootExpanded ? L"- World_Scene" : L"+ World_Scene", 46, true,
         rootExpanded);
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
  int rows = (a.left.h - 125) / 28;
  if (rows < 0)
    rows = 0;
  int maxScroll = total > rows ? total - rows : 0;
  scrollIndex = clampInt(scrollIndex, 0, maxScroll);
  if (rootExpanded)
    for (int j = 0; j < rows && j + scrollIndex < total; j++) {
      int i = filtered[j + scrollIndex];
      Region row = {6, a.left.y + 83 + j * 28, a.left.w - 12, 26};
      roundedFill(d,row,i==(int)scene.selected?novaTheme::selected:panel,4);
      wchar_t name[64];
      meshName(name, scene.obj[i].kind);
      strAppend(name, L"  ");
      uintText(n, i + 1);
      strAppend(name, n);
      roundedFill(d,{row.x+11,row.y+9,8,8},i==(int)scene.selected?accent:novaTheme::color(0x70839A),2);
      label(d,{row.x+27,row.y,row.w-30,row.h},name,i==(int)scene.selected?accent:text);
      if (hitCount < 256)
        hits[hitCount++] = {row, 1000 + (U)i, !play};
    }
  if (a.left.h > 110) {
    int yy = a.left.y + a.left.h - 29;
    button(d, {6, yy, 51, 23}, L"+ Add", 6, !play);
    button(d, {61, yy, 55, 23}, L"Delete", 8, !play && scene.count);
    if (a.left.w > 155)
      button(d, {120, yy, a.left.w - 126, 23}, L"Copy", 21,
             !play && scene.count &&
                 fits(scene, assets, scene.obj[scene.selected].kind));
  }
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
    paintRig(d);
    RestoreDC(d, gizState);
  }
  roundedFill(d,{a.view.x+8,a.view.y+8,128,26},novaTheme::field,5);
  label(d, {a.view.x + 13, a.view.y + 8, 118, 23},
        play ? (paused ? L"PAUSED" : L"SIMULATION / PLAY")
             : staticModelVisible?L"Full-detail preview":L"Perspective / 3D",
        text);
  if (!game.active && a.view.w >= 250 && a.view.h > 100) {
    int gx=a.view.x+(a.view.w>=560?150:8),gy=a.view.y+(a.view.w>=560?8:35);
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
  if(!focusWorkspace){
  int rightHits=hitCount;
  int rightClip=SaveDC(d);
  if(rightClip)IntersectClipRect(d,a.right.x,a.right.y,a.right.x+a.right.w,a.right.y+a.right.h);
  int rx = a.right.x + 9, rw = a.right.w - 18, y = a.right.y + 3;
  label(d, {rx, y, rw, 24}, L"INSPECTOR", muted);
  y += 30;
  if (scene.count) {
    Object &o = scene.obj[scene.selected];
    wchar_t name[64];
    meshName(name, o.kind);
    strAppend(name, L"  ");
    uintText(n, scene.selected + 1);
    strAppend(name, n);
    roundedFill(d,{rx,y,rw,52},novaTheme::field,5);
    label(d,{rx+10,y+3,rw-20,23},name,text);
    label(d,{rx+10,y+25,rw-20,20},o.dynamic?L"Mesh object / Rigid body":L"Mesh object / Static",muted);
    y+=61;
    int tw = (rw - 4) / 3;
    button(d, {rx, y, tw, 23}, L"Transform", 48, true, inspectorTab == 0);
    button(d, {rx + tw + 2, y, tw, 23}, L"Material", 49, true,
           inspectorTab == 1);
    button(d, {rx + 2 * (tw + 2), y, tw, 23}, L"Physics", 50, true,
           inspectorTab == 2);
    y += 30;
    if (inspectorTab == 0) {
      const wchar_t *labels[] = {L"X", L"Y", L"Z", L"Yaw", L"X", L"Y", L"Z"};
      float vals[] = {o.x, o.y, o.z, o.angle, o.sx, o.sy, o.sz};
      int rh = 25;
      if(rw>=200){
        const int first[]={0,3,4}, count[]={3,1,3};
        const P group[]={L"POSITION",L"ROTATION / YAW",L"SCALE"};
        for(int g=0;g<3;g++){
          if(y+60>a.right.y+a.right.h-6)break;
          label(d,{rx,y,rw,20},group[g],muted);rectFill(d,{rx,y+20,rw,1},edge);y+=26;
          int cell=(rw-8)/3;
          for(int k=0;k<count[g];k++){
            int i=first[g]+k,x=rx+k*(cell+4);
            int width=count[g]==1?rw:cell;
            wchar_t value[32],field[48]={};
            if(editing==i){
              int t=0;while(entryText[t]){value[t]=entryText[t];t++;}value[t++]=L'|';value[t]=0;
            }else floatText(value,vals[i]);
            strCopy(field,labels[i]);strAppend(field,L" ");strAppend(field,value);
            button(d,{x,y,width,26},field,200+i,!play,editing==i);
          }
          y+=39;
        }
        if(y+99<a.right.y+a.right.h){
          rectFill(d,{rx,y,rw,1},edge);y+=8;
          label(d,{rx,y,rw,20},L"MATERIAL / PREVIEW",muted);y+=23;
          roundedFill(d,{rx,y,rw,36},rgb(o.r,o.g,o.b),4);y+=43;
          button(d,{rx,y,rw,26},L"Open material settings",49,true);y+=30;
        }
      }else for (U i = 0; i < 7; i++) {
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
      label(d,{rx,y,rw,22},L"PBR / OBJECT MATERIAL",accent);y+=24;
      auto mat=materialPreset(o.material);
      wchar_t info[80]=L"Metallic  ",value[32];
      floatText(value,mat.metallic);strAppend(info,value);strAppend(info,L"  Roughness  ");
      floatText(value,mat.roughness);strAppend(info,value);
      label(d,{rx,y,rw,22},info,muted);y+=24;
      const P presetNames[]={L"Flat",L"Matte",L"Metal",L"Checker",L"Rough metal"};
      int half=(rw-4)/2;
      for(int i=0;i<5;i++){
        if(y+(i/2)*28+24>a.right.y+a.right.h-4)break;
        button(d,{rx+(i%2)*(half+4),y+(i/2)*28,half,24},presetNames[i],81+i,!play,o.material==U(i));
      }
      y+=84;
      label(d,{rx,y,rw,20},materialMode?L"Viewport override active":gpuUsed?L"Object material / saved":L"CPU / flat-light fallback",muted);
      y+=22;
      label(d,{rx,y,rw,20},L"LIGHTING / VIEWPORT",accent);y+=22;
      int third=(rw-8)/3;
      button(d,{rx,y,third,24},L"Studio",27,true,lightMode==0);
      button(d,{rx+third+4,y,third,24},L"Day",28,true,lightMode==1);
      button(d,{rx+2*(third+4),y,third,24},L"Sunset",29,true,lightMode==2);
      y+=28;
      button(d,{rx,y,rw,24},L"Ground shadows",30,true,showShadows);
    } else {
      label(d, {rx, y, rw, 24}, L"Physics / Collider", muted);
      y += 28;
      button(d, {rx, y, rw, 26}, o.dynamic ? L"Rigid body" : L"Static body", 10,
             !play, o.dynamic);
      y += 34;
#ifdef NOVA_JOLT_EDITOR
      label(d,{rx,y,rw,24},(play?joltActive:preferJolt)?L"Jolt / oriented box":L"Native / rotated AABB",text);
#else
      label(d, {rx, y, rw, 24}, L"Collider: rotated bounds (AABB)", text);
#endif
      y += 26;
#ifdef NOVA_JOLT_EDITOR
      if(joltActive){label(d,{rx,y,rw,20},L"Jolt simulation active",accent);}
      else
#endif
      if(play&&o.dynamic){
        label(d,{rx,y,rw,20},physics.body[scene.selected].grounded?L"State: Grounded":L"State: Airborne",accent);
      }else{
        label(d,{rx,y,rw,20},L"Simulation settings / global",muted);
      }
      y+=23;
      int third=(rw-8)/3;
      label(d,{rx,y,rw,20},L"Gravity",muted);y+=21;
      button(d,{rx,y,third,24},L"Earth",32,true,physicsSettings.gravity==9.81f);
      button(d,{rx+third+4,y,third,24},L"Moon",33,true,physicsSettings.gravity==1.62f);
      button(d,{rx+2*(third+4),y,third,24},L"Zero",34,true,physicsSettings.gravity==0);
      y+=28;
      label(d,{rx,y,rw,20},L"Friction",muted);y+=21;
      button(d,{rx,y,third,24},L"Low",35,true,physicsSettings.friction==0);
      button(d,{rx+third+4,y,third,24},L"Med",36,true,physicsSettings.friction==5);
      button(d,{rx+2*(third+4),y,third,24},L"High",37,true,physicsSettings.friction==12);
      y+=28;
      label(d,{rx,y,rw,20},L"Bounce",muted);y+=21;
      button(d,{rx,y,third,24},L"Off",38,true,physicsSettings.bounce==0);
      button(d,{rx+third+4,y,third,24},L"Med",39,true,physicsSettings.bounce==.4f);
      button(d,{rx+2*(third+4),y,third,24},L"High",40,true,physicsSettings.bounce==.8f);
      y+=28;
      button(d,{rx,y,third,24},L"+X",41,play&&o.dynamic);
      button(d,{rx+third+4,y,third,24},L"+Z",42,play&&o.dynamic);
      button(d,{rx+2*(third+4),y,third,24},L"+Y",43,play&&o.dynamic);
      y+=26;
    }
    if (o.kind >= 2 && y + 30 < a.right.y + a.right.h) {
      auto &mesh = assets.meshes[o.kind - 2];
      wchar_t details[90] = L"MESH    ";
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
  if(rightClip)RestoreDC(d,rightClip);
  // Clip input areas too; controls below a short inspector must not intercept browser input.
  int kept=rightHits;
  for(int i=rightHits;i<hitCount;i++){
    auto q=hits[i].r;
    if(q.x>=a.right.x&&q.y>=a.right.y&&q.x+q.w<=a.right.x+a.right.w&&q.y+q.h<=a.right.y+a.right.h)hits[kept++]=hits[i];
  }
  hitCount=kept;
  browser(d, a.bottom, bg, panel, text, accent, muted);
  }
  rectFill(d, {0, h - 24, w, 24}, bg);
  rectFill(d,{0,h-24,w,1},edge);
  roundedFill(d,{12,h-15,7,7},dirty?accent:novaTheme::green,3);
  wchar_t info[128] = L"Objects: ";
  uintText(n, scene.count);
  strAppend(info, n);
  strAppend(info,
            play ? (paused ? L" | Paused" : L" | Physics 60 Hz") : L" | Edit");
  strAppend(info, dirty ? L" | Unsaved" : L" | Ready");
  label(d, {26, h - 24, w - 190, 24}, info, muted);
  label(d, {w - 148, h - 24, 140, 24},
        rendererName(), accent);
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
  if(id>=169&&id<=172){if(game.active)return;searchFocus=0;editing=-1;
   if(id==172)cmd(id);else{focusWorkspace=false;contentTab=id==169?0:id==170?4:3;trace("Studio workspace switched\r\n");InvalidateRect(wnd,nullptr,0);}return;}
  if (id >= 200 && id < 207 && !play && scene.count) {
    editing = int(id - 200);
    entryText[0] = 0;
    searchFocus = 0;
    InvalidateRect(wnd, nullptr, 0);
    return;
  }
  if(id==90||id==156){contentTab=id==90?4:5;searchFocus=0;InvalidateRect(wnd,nullptr,0);return;}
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
  U found = pickMesh(scene, assets, c, float(x - v.x), float(y - v.y));
  if (found < scene.count) {
    scene.selected = found;
    scrollIndex = (int)found;
    InvalidateRect(wnd, nullptr, 0);
  }
}
