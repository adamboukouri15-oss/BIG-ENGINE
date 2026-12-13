BIG ENGINE V8.3.2 — Advanced Editor

Move and scale XYZ gizmos, Y rotation, snapping, 24-step undo/redo, duplication, same-path updater. Drag colored handles; Orbit tool restores camera-only input. Ctrl+Z/Y/D for undo/redo/duplicate. Existing .bign format retained. Native rendering remains event-driven GDI. Material textures, external models, project manager are not implemented in this release. Windows interactive testing required.

V8.3.1: updater command is encoded UTF-16LE Base64 to avoid multiline command-line parsing issues. Adds startup and connection diagnostics. Windows runtime still needs validation.

V8.3.2: graphical Windows Forms Update Center, no visible PowerShell console. Background runspaces for network and installation, fixed HTTPS feed, explicit confirmation, verified same-path replacement and backup. Requires Windows PowerShell 5.1 and .NET Windows Forms. CI checks manifest validation; Windows GUI and end-to-end installation still require testing.
