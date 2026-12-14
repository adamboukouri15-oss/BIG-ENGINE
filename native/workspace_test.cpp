#include "core.h"
#include "ui_layout.h"
#include "render_math.h"
#include "workspace.h"
#include <cassert>
#include <cmath>
#include <cstdio>
int main(){for(int w=640;w<=1920;w+=80)for(int h=400;h<=1080;h+=40){auto l=layoutFor(w,h,400,460,420);assert(l.view.w>0&&l.view.h>0);assert(l.right.x+l.right.w==w);assert(l.bottom.w==(wideEditor(w,h)?w:l.right.x));assert(l.bottom.y+l.bottom.h==h);assert(l.right.y+l.right.h==(wideEditor(w,h)?l.bottom.y:h-22));}
assert(matchesText(L"Diamond 12",L"MOND"));assert(!matchesText(L"Cube 1",L"Gem"));wchar_t q[5]={};assert(appendSearch(q,5,L'A'));assert(appendSearch(q,5,8)&&!q[0]);auto c=makeCamera(700,400,35,24,12,0,0);Vec p={1,0,-2};Screen sc;assert(project(c,cameraPoint(c,p),sc));Vec out;assert(groundPick(c,(float)sc.x,(float)sc.y,out));assert(std::fabs(out.x-p.x)<.15f&&std::fabs(out.z-p.z)<.15f);puts("Workspace layout, search and ground placement tests passed");}
