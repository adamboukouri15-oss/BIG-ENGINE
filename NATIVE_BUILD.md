# BIG ENGINE Native development

The Windows editor lives in `native/`. The V8.1 archive is historical. Do not extract it over the working tree. The web editors have their own format and feed.

## Build and test

From the repository root on Linux with Python 3, GCC, Clang, LLD and PowerShell 7 installed, run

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
g++ -std=c++17 -O2 benchmark.cpp -o build/benchmark
./build/benchmark
```

The build creates an unsigned Windows x64 GUI executable in `native/build/`. The development branch retains the published 8.6.1 base version and executable name for updater compatibility. The title identifies the development build. The updater self-test exercises manifest validation only.

The development workflow uploads a temporary artifact and runs on Windows Server 2022. The scene tests exercise real file I/O. Run those tests only in a disposable working directory. The editor test uses the window title heartbeat and Play/Stop commands. Its GDI handle check covers one short run. Run a longer interactive test on Windows 10 and 11 before considering a release.

## Publication

Development checks have read-only repository permissions. The separate main workflow can publish a newer version automatically on main. Keep `native/version.txt`, the updater version and the public manifest unchanged during development. Validate the candidate on Windows before advancing the version. Never reuse a published binary name for a new release.

The native feed remains https://raw.githubusercontent.com/adamboukouri15-oss/BIG-ENGINE/main/native-latest.json . The web editor uses `latest.json`.
