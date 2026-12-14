# NOVA ENGINE Native development

The Windows editor lives in `native/`. The V8.1 archive is historical. Do not extract it over the working tree. The web editors have their own format and feed.

## Build and test

From the repository root on Linux with Python 3, GCC, Clang, LLD, GNU binutils and PowerShell 7 installed, run

```bash
set -eu
cd native
mkdir -p build
for source in *test.cpp; do
  g++ -std=c++17 -O2 "$source" -o build/check
  ./build/check
done
pwsh -NoProfile -NonInteractive -File update.ps1 -SelfTest
python3 build.py
python3 ../security/verify.py build/*_Native_Editor.exe
g++ -std=c++17 -O2 benchmark.cpp -o build/benchmark
./build/benchmark
```

The build creates an unsigned Windows x64 GUI executable in `native/build/`. The development branch retains the published 8.6.1 base version and legacy update manifest identifiers for compatibility; the development executable uses the NOVA_ENGINE prefix. The title identifies the development build. The updater self-test exercises manifest validation only.

The development workflow uploads a temporary artifact and runs on Windows Server 2022. The scene tests exercise real file I/O. Run those tests only in a disposable working directory. The editor test uses the window title heartbeat and Play/Stop commands. Its GDI handle check covers one short run. Run a longer interactive test on Windows 10 and 11 before considering a release.

## Publication

This branch replaces the automatic publish-on-version-bump step with read-only candidate builds. The existing workflow on main remains unchanged until reviewed changes are merged. Do not advance the version on the old workflow. The candidate artifact is unsigned and expires after seven days. The job checks the executable against the build digest before Windows tests and Defender scans. A skipped scan fails the check.

See [the release security review](security/REVIEW.md) for the promotion criteria and checksum files. A signed final executable will have different bytes. Never copy a candidate checksum into the production manifest.

The canonical native feed is now https://raw.githubusercontent.com/adamboukouri15-oss/NOVA-ENGINE/main/native-latest.json . The web editor uses `latest.json`.
