#pragma once
static void metric(H d, int x, int y, int width, P title, float v, P units,
                   D color) {
  wchar_t line[96], value[32];
  strCopy(line, title);
  if (v < 0)
    strAppend(line, L"—");
  else {
    floatText(value, v);
    strAppend(line, value);
    strAppend(line, units);
  }
  label(d, {x, y, width, 23}, line, color);
}
static void browser(H d, Region r, D bg, D panel, D text, D accent, D muted) {
  int top = r.y + 7, end = r.y + r.h - 24;
  rectFill(d, r, panel);
  rectFill(d,{0,r.y,r.w,1},novaTheme::border);
  const P names[]={L"Content",L"Meshes",L"Console",L"Profiler",L"Animation",L"Skeleton"};
  const U ids[]={51,52,53,70,90,156};
  int x=8;int tabWidth=clampInt((r.w-40)/6,44,78);
  for(int i=0;i<6;i++){int bw=tabWidth+(i==4&&r.w>=620?12:0);if(x+bw>r.w-4)break;
   button(d,{x,top,bw,28},names[i],ids[i],i<4||!game.active,contentTab==U(i));x+=bw+4;}
  if (r.w > 800 && contentTab < 2 && x+8<r.w-270) {
    button(d, {r.w - 270, top, 104, 25}, L"+ Import mesh", 66, !play);
    button(d, {r.w - 160, top, 152, 25},
           *assetSearch ? assetSearch : L"Search assets...", 54, true,
           searchFocus == 2);
  }
  rectFill(d,{0,top+30,r.w,1},novaTheme::border);
  top += 38;
  if(contentTab==5){
    label(d,{10,top,r.w-20,20},importedVisible?(importedSkin.vertices?L"Imported glTF / weighted mesh":L"Imported glTF rig / bone preview"):L"Humanoid demo rig / 15 parent-linked bones",muted);
    if(importedVisible){
      if(end-top>=49){
        int bw=(r.w-24)/4;
        button(d,{10,top+24,bw-3,24},L"Import rig",161,!play);
        button(d,{10+bw,top+24,bw-3,24},L"Preview",162,!play);
        button(d,{10+bw*2,top+24,bw-3,24},L"Stop",163,importedPreview);
        button(d,{10+bw*3,top+24,bw-3,24},L"Hide",164,!play);
      }
      if(end-top>=78){
        int bw=(r.w-24)/4;bool change=importedClips.count>1&&(!play||(importedPreview&&!importedClips.blending()));
        button(d,{10,top+52,bw-3,24},L"Previous",166,change);
        button(d,{10+bw,top+52,bw-3,24},L"Next",165,change);
        wchar_t info[48]=L"Clip ",n[16];
        uintText(n,importedClips.active+1);strAppend(info,n);strAppend(info,L" / ");
        uintText(n,importedClips.count);strAppend(info,n);
        label(d,{10+2*bw,top+52,2*bw-3,24},info,accent);
      }
      if(end-top>=106){
        label(d,{10,top+80,r.w-20,20},importedClips.blending()?L"Crossfade in progress":L"Loop playback / 0.25 s crossfade",muted);
      }
      return;
    }
    if(end-top>=49){
      int bw=(r.w-24)/4;
      button(d,{10,top+24,bw-3,24},L"Create rig",152,!play,rigVisible);
      button(d,{10+bw,top+24,bw-3,24},L"Preview",153,!play&&rigVisible);
      button(d,{10+2*bw,top+24,bw-3,24},L"Stop",154,rigPreview);
      button(d,{10+3*bw,top+24,bw-3,24},L"Hide",155,!play&&rigVisible);
    }
    if(end-top>=78){
      button(d,{10,top+52,r.w>400?148:r.w-20,24},L"Weighted mesh",157,!play&&rigVisible,skinVisible);
      if(r.w>400)label(d,{170,top+52,r.w-180,24},L"168 vertices / 280 triangles / demo only",text);
    }
    if(end-top>=106){
      int bw=(r.w-24)/3;Motion active=rigPreview?locomotion.state:selectedMotion;
      button(d,{10,top+80,bw-3,24},L"Idle",158,rigVisible&&(!play||rigPreview),active==Motion::idle);
      button(d,{10+bw,top+80,bw-3,24},L"Walk",159,rigVisible&&(!play||rigPreview),active==Motion::walk);
      button(d,{10+bw*2,top+80,bw-3,24},L"Run",160,rigVisible&&(!play||rigPreview),active==Motion::run);
    }
    if(end-top>=134){
      int bw=(r.w-24)/4;
      button(d,{10,top+108,bw-3,24},L"Import rig",161,!play);
      button(d,{10+bw,top+108,bw-3,24},L"Preview",162,!play&&importedVisible);
      button(d,{10+bw*2,top+108,bw-3,24},L"Stop",163,importedPreview);
      button(d,{10+bw*3,top+108,bw-3,24},L"Hide",164,!play&&importedVisible);
    }
    return;
  }
  if(contentTab==4){
    if(r.w<300||end-top<70)return;
    label(d,{10,top,r.w-20,20},L"Transform clip / 2 seconds / .nva",muted);
    int kw=(r.w-24)/5;
    P times[]={L"0.0 s",L"0.5 s",L"1.0 s",L"1.5 s",L"2.0 s"};
    for(unsigned i=0;i<5;i++)button(d,{10+int(i)*kw,top+24,kw-3,25},times[i],91+i,!play&&scene.count,animationClip.has(i));
    int y=top+53;
    rectFill(d,{12,y,r.w-24,5},novaTheme::field);
    if(animationPreview)rectFill(d,{12,y,(r.w-24)*int(animationClip.frame)/120,5},accent);
    y+=11;
    if(y+25<=end){
      int bw=(r.w-24)/4;
      button(d,{10,y,bw-3,24},L"Preview",96,!play&&scene.count&&animationClip.ready());
      button(d,{10+bw,y,bw-3,24},L"Stop",99,animationPreview);
      button(d,{10+2*bw,y,bw-3,24},L"Loop",97,!game.active,animationClip.loop);
      button(d,{10+3*bw,y,bw-3,24},L"Clear",98,!play);
      if(y+52<=end){
        button(d,{10,y+27,bw*2-3,24},L"Save clip",150,!play&&animationClip.mask);
        button(d,{10+bw*2,y+27,bw*2-3,24},L"Open clip",151,!play);
      }
    }
    return;
  }
  if (contentTab == 3) {
    button(d, {10, top, 135, 24}, L"Detect hardware", 68, !game.active);
    label(d, {155, top, r.w - 160, 24}, hardware, accent);
    int col = r.w / 3;
    metric(d, 12, top + 30, col - 12, L"Editor   ", stats.fps, L" FPS", text);
    metric(d, 12 + col, top + 30, col - 12, L"Last paint   ", stats.paintMs,
           L" ms", text);
    metric(d, 12 + 2 * col, top + 30, col - 12, L"RAM   ",
           stats.ram ? stats.ram : -1, L" MiB", text);
    metric(d, 12, top + 56, col - 12, L"First paint   ", stats.firstMs, L" ms",
           text);
    metric(d, 12 + col, top + 56, col - 12, L"Mesh load   ",
           hasImportTime ? importMs : -1, L" ms", text);
    wchar_t facesText[64] = L"Submitted faces   ", number[16];
    uintText(number, visibleFaces);
    strAppend(facesText, number);
    label(d, {12 + 2 * col, top + 56, col - 12, 23}, facesText, text);
    label(
        d, {12, top + 84, r.w - 24, 23},
        gpuUsed && materialMode ? L"D3D11 / viewport material override" : rendererName(),
        muted);
#ifdef NOVA_JOLT_EDITOR
    if(joltActive){if(top+132<end)label(d,{12,top+108,r.w-24,23},L"Physics: Jolt active",accent);}
    else
#endif
    if(play){
      wchar_t phys[112]=L"Physics: ",num[24];
      uintText(num,physics.dynamicCount);strAppend(phys,num);strAppend(phys,L" dynamic / ");
      uintText(num,physics.contacts);strAppend(phys,num);strAppend(phys,L" contacts / ");
      uintText(num,physics.pairTests);strAppend(phys,num);strAppend(phys,L" pair checks / ");
      uintText(num,physics.triggerPairs);strAppend(phys,num);strAppend(phys,L" triggers");
      if(top+132<end)label(d,{12,top+108,r.w-24,23},phys,accent);
    }
    return;
  }
  if (contentTab == 2) {
    label(d, {13, top, r.w - 26, 26}, lastAction, accent);
    label(d, {13, top + 28, r.w - 26, 26},
          play    ? L"Simulation active"
          : dirty ? L"Scene has unsaved edits"
                  : L"Scene ready",
          text);
    label(d, {13, top + 56, r.w - 26, 26},
          L"Session log   /   %TEMP%\\" NOVA_LOG_W, muted);
    return;
  }
  int left = r.w > 650 ? 138 : 100;
  rectFill(d,{0,top,left,end-top},bg);
  if(end-top>=100){label(d,{10,top,left-20,18},L"LIBRARY",muted);}
  P categories[] = {L"All assets", L"Models", L"Materials"};
  int categoryY=top+(end-top>=100?22:0);
  for (int i = 0; i < (contentTab == 1 ? 1 : 3); i++)
    button(d, {7, categoryY + i * 26, left - 13, 24},
           contentTab == 1 ? L"Imported" : categories[i], 55 + i, true,
           category == U(i));
  int tileW=r.w>=1000?150:100,tileH=end-top>=125?116:91;
  int cols = (r.w - left - 8) / tileW, rows = (end - top) / tileH;
  if (cols < 1 || rows < 1)
    return;
  int pageSize = cols * rows;
  U visible[MaxMeshes + 5], total = 0;
  P materials[] = {L"Slate", L"Sand", L"Forest"};
  D colors[] = {0xa8846b, 0x75b5d4, 0x5e8c4d};
  for (U i = 0; i < assets.count + 5; i++) {
    // Imported meshes first, then the built-in meshes and material presets.
    U k = i < assets.count ? assets.count + 1 - i : i - assets.count;
    bool material = i >= assets.count + 2;
    if (contentTab == 1 && i >= assets.count)
      continue;
    if ((category == 1 && material) || (category == 2 && !material))
      continue;
    wchar_t title[48];
    if (material)
      strCopy(title, materials[k - 2]);
    else
      meshName(title, k);
    if (matchesText(title, assetSearch))
      visible[total++] = material ? 100 + k - 2 : k;
  }
  int pages = total ? (total - 1) / pageSize : 0;
  assetPage = clampInt(assetPage, 0, pages);
  if (pages) {
    button(d, {9, categoryY + 79, 32, 22}, L"<", 71, assetPage > 0);
    button(d, {45, categoryY + 79, 32, 22}, L">", 72, assetPage < pages);
  }
  if (!total)
    label(d, {left + 17, top, r.w - left - 24, 25},
          contentTab ? L"Import a mesh to populate this library."
                     : L"No matching assets",
          muted);
  for (int i = 0; i < pageSize && U(assetPage * pageSize + i) < total; i++) {
    U k = visible[assetPage * pageSize + i];
    Region card = {left+8+i%cols*tileW,top+i/cols*tileH,tileW-6,tileH-5};
    bool mat = k >= 100;
    bool selected = !mat && scene.count && scene.obj[scene.selected].kind == k;
    roundedFill(d,card,selected?novaTheme::accent:novaTheme::raised);
    roundedFill(d,{card.x+1,card.y+1,card.w-2,card.h-2},novaTheme::raised);
    roundedFill(d,{card.x+5,card.y+5,card.w-10,card.h-30},novaTheme::field,4);
    Object o = {0, 0, 0, 1.66f, 1.66f, 1.66f, .44f, .64f, .98f, 0, 0, 0, 0};
    wchar_t title[48];
    if (mat) {
      strCopy(title, materials[k - 100]);
      applyColor(o, colors[k - 100]);
    } else {
      meshName(title, k);
      o.kind = k;
      if (k == 1)
        applyColor(o, 0x53aafa);
      if (k >= 2) {
        auto size = assets.meshes[k - 2].extent;
        o.sx = size.x;
        o.sy = size.y;
        o.sz = size.z;
        applyColor(o, 0xffaa95);
      }
    }
    int previewH=card.h-(tileH>100?44:27);
    preview(d,{card.x+6,card.y+6,card.w-12,previewH-6},o);
    label(d,{card.x+8,card.y+previewH,card.w-16,22},title,text);
    if(tileH>100)label(d,{card.x+8,card.y+previewH+19,card.w-16,17},mat?L"Material":k>=2?L"Imported mesh":L"Primitive",muted);
    if (hitCount < 256)
      hits[hitCount++] = {
          card, mat ? 62 + k - 100 : 300 + k,
          !play && (mat ? bool(scene.count) : fits(scene, assets, k))};
  }
}
