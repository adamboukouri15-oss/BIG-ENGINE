BIG ENGINE V8.2.0 Native Editor (Windows x64)

V8.1 editor plus Check for Updates. The updater uses Windows PowerShell, a fixed HTTPS GitHub raw manifest, explicit download and install confirmation, SHA-256 and PE x64 checks, and same-path replacement with a backup after the editor closes. It does not modify scene files or elevate privileges. Releases are unsigned. Windows execution and end-to-end update have not been tested. The previous V8.1 archive is historical; current source is in native/.

Build: Python 3, clang++ and lld-link on PATH; python build.py. Core, render and UI tests: compile test.cpp, render_test.cpp and ui_test.cpp with g++ -std=c++17 -O2 and run each. For future releases, increment version.txt, the current version in update.ps1 and the version labels in main.cpp, then build and publish through GitHub Actions.
