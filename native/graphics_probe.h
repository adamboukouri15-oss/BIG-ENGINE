#pragma once
// Diagnostic only. Never bind an untested device to the editor window.
DLL H LoadLibraryExW(P, H, D);
DLL H GetProcAddress(H, const char *);
DLL B FreeLibrary(H);
static P probeHardware() {
  H dll = LoadLibraryExW(L"d3d11.dll", nullptr, 0x800);
  if (!dll)
    return L"Direct3D 11 runtime unavailable";
  using Create = I (*)(H, U, H, U, const U *, U, U, H *, U *, H *);
  auto create = (Create)GetProcAddress(dll, "D3D11CreateDevice");
  U level = 0;
  I result = create ? create(nullptr, 1, nullptr, 0, nullptr, 0, 7, nullptr,
                             &level, nullptr)
                    : -1;
  FreeLibrary(dll);
  if (result < 0)
    return L"D3D11 hardware device unavailable";
  switch (level) {
  case 0xb000:
    return L"D3D11 hardware   /   feature level 11.0";
  case 0xa100:
    return L"D3D11 hardware   /   feature level 10.1";
  case 0xa000:
    return L"D3D11 hardware   /   feature level 10.0";
  default:
    return L"D3D11 hardware   /   feature level 9.x";
  }
}
