BIG ENGINE V8.1.0 Native Editor (Windows x64)

Based on V8.0.2 Diagnostic. Uses GDI software renderer with event-driven redraw in Edit mode. New toolbar, selectable scene hierarchy, transform inspector (+/-), physics body and color controls, primitive palette, project status, mouse orbit, object selection and zoom. Starts maximized. Retains diagnostic UI heartbeat and .bign binary scene format. Separate from web editor V7; no online updater or import of .big.json yet.

Build: Python 3, clang++ and lld-link on PATH; python build.py. Linux tests: g++ -std=c++17 test.cpp -o test && ./test; repeat for render_test.cpp and ui_test.cpp. Tests cover core, projection, layout and bounded inspector changes; Windows GUI has not been run here. Unsigned EXE.
