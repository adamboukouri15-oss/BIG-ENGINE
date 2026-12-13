# BIG ENGINE Native build

The native V8.1 editor is separate from the V7 web editor. Upload the original `BIG_ENGINE_V8_1_Source.zip` at the repository root, or extract all of its files to `native/`. The archive contains C++ sources, the original ICO, build.py and three test executables' sources.

The GitHub Actions workflow `native-build.yml` runs the three test programs, cross-compiles a Windows x64 EXE with Clang/LLD and attaches the executable and SHA256SUMS.txt to the run. Use Actions > BIG ENGINE Native build > Run workflow for manual builds. No native auto-install is configured; artifacts are unsigned and need Windows testing before distribution. The existing `latest.json` remains reserved for the web editor.

Original source archive SHA-256: `78f43ee5752ee52c94034c9d64436f4a31271cd0f5b9a1e6540cc045ac6266d2`.
