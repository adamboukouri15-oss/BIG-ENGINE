# NOVA ENGINE

Native Windows x64 editor and Crystal Quest development branch.

- [Open the editor milestone guide](EDITOR-MILESTONE.md) for the Harbor district, OBJ import, transform editing, profiler and project compatibility.
- [Build and run the tests](NATIVE_BUILD.md) with Python, Clang and LLD. The old V8.1 source archive and HTML editors are historical.
- [Review release security](security/REVIEW.md) before distribution. Development artifacts are unsigned. The official update channel remains on V8.6.1.

Development builds use their real version from native/version.txt (currently V9.2.2), a matching EXE filename and versioned log. The Update Center displays the development and published stable versions separately and finds recent successful DEV builds and offers their GitHub run page; automatic installation remains disabled pending trusted signing and release review. Download candidates from successful GitHub Actions runs; artifacts expire after 30 days. No automatic stable promotion.

NOVA ENGINE is the new display brand of BIG ENGINE. The renamed repository and native update feed use NOVA-ENGINE. Legacy manifest product/file identifiers, .bign project format and historical binaries are retained for compatibility. Older installed editors still contain the previous raw URL; that URL must be tested independently, because GitHub repository-page redirects do not prove raw feed compatibility. The original icon is retained. This is an unsigned development candidate, not a public release.
