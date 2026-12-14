# NOVA ENGINE | Native editor and assets

Windows x64 development branch `dev/editor-assets`, based on Crystal Quest commit `031052b`. The official channel and updater still use the existing version. Production release is on hold.

## Using this build

- **File → Harbor district** creates an editable street. Six buildings instance the original geometry in [Depot.obj](native/samples/Depot.obj). All 119 objects, including trees, road markings, windows and benches, can be selected. The sample uses original project geometry and no third-party art.
- **File → Import OBJ** loads a local model and places it at the current camera target. Use the Content Browser to search by filename, click a thumbnail to add another instance, or drag one onto the viewport ground. Imported and built-in mesh previews use the same face data and lighting as the viewport. The material cards apply preset colors. The Material tab opens a color picker.
- **Click a transform value** and type a replacement. Enter applies the change, Escape cancels it. Position ranges from −1000 to 1000, yaw from −36000 to 36000, and dimensions from 0.1 to 30. Invalid input remains in the field. Undo and redo work with the existing scene history. Right-click for creation and selection commands.
- Drag the viewport to orbit. Scroll to zoom. Pick an object by clicking its nearest rendered surface. Drag a dock boundary to resize the hierarchy, inspector or browser. **Edit → Reset dock layout** restores their defaults. Panels have fixed positions.
- **Profiler → Detect hardware** attempts a Direct3D 11 hardware device query using the system runtime. It reports the available default feature level or an unavailable result. Rendering remains on the CPU in either case. The profiler reports paints per second over the last sampling interval, duration of the previous paint, process working set, first paint since native entry, last OBJ load excluding the file picker and submitted faces. Idle editor FPS reflects event-driven redraws. Physics and painting run at different rates.
- Use **Play** for simulation, **Crystal Quest** for the prototype, and **Stop** to return to editing. WASD or arrows move the player, Space jumps and Escape exits the prototype. The original demo is still available from File.

## Scope and compatibility

The portable [OBJ reader](native/assets.h) accepts geometry from position and face records, positive and relative vertex indices, and slash-delimited corner forms. It fan-triangulates convex polygons. Triangulate concave faces before importing. Coordinates are normalized around the bounds center with a longest dimension of two units. Non-ASCII filename characters become underscores in the display label. Paths use UTF-16 on Windows. Normals, material libraries, groups and UVs are not imported. No referenced external paths or commands are followed.

Limits are 1 MiB per OBJ, 1,024 positions, 2,048 triangles per model, eight imported mesh slots, 8,192 instanced mesh triangles and 128 objects. Imports are synchronous. Slots stay valid across undo and redo. Save and reopen to discard unreferenced meshes. Reimporting a file creates a separate asset. Only meshes used by placed objects persist.

[MeshProject](native/mesh_project.h) retains the 6,668-byte BIG8 scene for primitive-only scenes. Mesh scenes append a BGM1 identifier and count followed by validated fixed-size mesh records. Kinds 0 and 1 remain cube and diamond. Higher kinds address the embedded mesh table. Saving compacts a copy and writes through the same temporary file and replacement logic as before. Old editors cannot read extended files. Keep a separate copy for old versions. The representation remains tied to the little-endian Windows layout. Mesh physics uses axis-aligned bounding boxes.

## Engineering decisions

- The [editor](native/editor.h), [session and profiler](native/editor_session.h), [asset browser](native/browser_panel.h), [geometry and selection](native/geometry.h), [software renderer](native/software_renderer.h), [depth buffer](native/depth.h) and [hardware probe](native/graphics_probe.h) are separated from the Win32 message loop. These modules share some application state. They are not yet independent editor and runtime libraries.
- The CPU viewport uses a cached top-down DIB and reciprocal depth. More than 2.4 million pixels, a failed allocation, an exhausted triangle bounding-box budget or wireframe mode use the GDI polygon path. That fallback can show painter-order artifacts. The optional depth storage reserves up to 9.6 MB plus the color surface. The selected mesh is tinted. GDI still draws overlays, projected shadows and the grid.
- Direct3D 11 is the first Windows target because the system runtime supports explicit feature-level checks. OpenGL would require context creation, driver checks and extension loading. Neither GPU backend is active. Dear ImGui docking (MIT) needs a platform and render backend plus allocator and runtime integration in the current freestanding application. The first milestone retains native GDI controls. No dependency was added. A future glTF importer needs validated buffer/accessor ranges and an explicit external-resource policy. The current OBJ reader keeps those dependencies out of this build.
- Follow [native build instructions](NATIVE_BUILD.md) and [release security review](security/REVIEW.md). The automated Windows test uses the editor's real file dialogs and takes client-area captures on the disposable runner. It does not install an update. The previous Chrome warning remains unresolved. Signed distribution, Windows 10/11 and Pentium N5000 testing are outstanding.

This increment does not implement arbitrary panel docking, multi-selection, glTF/FBX, texture import, skeletal animation, scripting, audio, PBR, a GPU renderer, standalone export or the native updater replacement.

## Validation notes

The [gameplay baseline](https://github.com/adamboukouri15-oss/NOVA-ENGINE/actions/runs/49291767707) was successful. The first two workspace runs passed compilation and Defender. Their window automation left Save As open. The client captures also revealed painter-order problems over the road. The next iteration added reciprocal depth testing, a shared triangle visitor and nearest-surface picking. The dialog harness now locates the visible file edit and posts a click to the actual dialog button.

On Linux, GCC with AddressSanitizer and UndefinedBehaviorSanitizer passed 14 test executables. A separate local stress run with 50,000 seeded byte mutations of a short OBJ accepted 4,627 inputs, all of which passed mesh validation. Independent vertex and face limit tests rejected oversized inputs. The local software benchmark parsed the small depot 10,000 times in 7.81 ms and completed 2,000 district ray queries in 87.26 ms with GCC -O2. These are single host observations for in-memory operations.

### Verified Windows run

[Run 49296031316](https://github.com/adamboukouri15-oss/NOVA-ENGINE/actions/runs/49296031316) tested commit `33306a79de441a56de5f91e65dd7da5a0d1d9ded`. The [temporary editor captures](https://github.com/adamboukouri15-oss/NOVA-ENGINE/actions/runs/49296031316/artifacts/16755271793) show the actual Win32 client. They are test evidence only. No reference image is used in the application.

- All 14 C++ programs, the updater self-test, executable structure checks and two identical builds passed. The CI Windows GUI EXE was 355,328 bytes. SHA-256 was `a2ff57bfd8d8f39c57f68f2c59a6edd740cc5677516cee678b8fa213efde2f17`. The independent archive, source commit and executable digest checks matched. This hash applies only to the unsigned CI binary.
- Defender on Windows Server 2025 explicitly reported no threats with definitions 1.465.89.0. This does not establish Chrome clearance or publisher authenticity. The earlier dangerous-download report remains open.
- On Windows Server 2022 the harness tested real file I/O, startup, Play/Stop, Update Center launch and close, loading Harbor, importing a second Depot via the file picker, saving, deleting, undoing, saving again with byte-identical content, reopening the scene, probing D3D11, playing the scene, launching Crystal Quest and exiting. The initial Play cycle used 19 GDI handles before and after. The hardware query reported feature level 11.0. No GPU drawing or unsupported-driver machine was tested.
- First paint took 89.43 ms from application entry. The tiny Depot file took 0.09 ms to load after the dialog. In a captured 120-object simulation the profiler showed 21.29 editor paints/s, 8.83 ms for the last paint, 42.72 MiB working set and 802 submitted faces. Paint cost excludes time waiting for messages. These readings come from a hosted VM, not the target minimum device. The automatic test did not measure sustained gameplay performance or interact with every control.

### Change index

The [complete branch comparison](https://github.com/adamboukouri15-oss/NOVA-ENGINE/compare/031052beb0a6682739f0b374424ae8282eec5f89...33306a79de441a56de5f91e65dd7da5a0d1d9ded) lists the source, build and test changes. The first editor commit extracted panels, added mesh import/storage and diagnostics. The second shared geometry between selection and rendering and introduced CPU depth testing. The third expanded the sample and fixed Save As automation. The gameplay source, public update manifest, updater script and existing binaries are unchanged.
