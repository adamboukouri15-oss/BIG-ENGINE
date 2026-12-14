# NOVA ENGINE UI/UX V2.0 — Figma integration (development)

Design source: [NOVA ENGINE Design System V1.0](https://www.figma.com/design/H4LUO15FEIQ1obGqyxuVdX?node-id=2-63).

The first implementation uses the original C++/Win32 renderer and editor commands. It applies the Figma dark colors to shared theme tokens, rounded controls, selected objects, search/edit fields and asset tiles. The responsive two-row toolbar and full-width asset browser are used on larger windows; compact windows retain the extended inspector layout. The native Windows menu and title bar are intentionally retained. Object names, scene objects, asset thumbnails, material information and the viewport use actual engine data, not the Figma mock scene. PBR presets remain viewport-wide; per-object PBR persistence is not implemented.

The wide inspector groups position/scale fields and displays the actual supported yaw rotation. Compact mode retains the existing +/- controls. Material tab uses the real PBR mode commands and shows their numerical preset values. The code does not add a third-party GUI dependency. Segoe UI remains the system font rather than bundling Inter.

Tests cover 35 combinations of window sizes for toolbar geometry and overlap, in addition to existing layout and engine tests. Windows automation exercises the actual custom Play/Stop toolbar, captures wide and compact layouts, and runs the previous D3D11/WARP PBR checks. Visual comparison and Windows hardware testing are not complete until the run is reviewed. The official V8.6.1 channel is unchanged.