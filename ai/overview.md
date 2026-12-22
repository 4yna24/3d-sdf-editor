# Overview

## Goal

A small Blender-like editor for SDF scenes:

- Add SDF shapes (sphere, box, ...), move them, change their numbers.
- See them in a 3D viewport, drawn by **ray marching** or as a **mesh**.
- Save, load and export.

## Main rules

1. **The SDF is the truth.** An object is a shape type and its numbers. Triangles are only made
   for drawing (mesh mode) and export. Never saved, never edited.
2. **Every change is an operator.** Menus, hotkeys, number fields and mouse drags all run operators.
   That gives undo, hotkeys and menus in one place.
3. **Describe once.** Each type lists its properties once. Properties editor, save, undo all read it.
4. **Register, don't hard-code.** Editors, shapes, operators, menus, engines are registered at startup.
5. **Layers.** Lower code calls up only through what higher code registered.
   See [code-structure.md](code-structure.md).
6. **Draw only on change.** When nothing changes, the app sleeps.

## Roadmap

Each step ends with a working program. Stubs for a step: `grep -rn "TODO(roadmap N" src`.

| Step | What | Status |
|---|---|---|
| 1 | CMake modules, SDL3 window, OpenGL, ImGui, `check_layers.py` | done |
| 2 | `wm`: main loop, event order, area tree, drag edges, editor type button, File → Quit | done |
| 3 | `props` paths, `scene` functions, operators, undo | done (copy / paste later) |
| 4 | Outliner and Properties: add, delete, select, rename, edit values | |
| 5 | Viewport: ray march engine on the GPU, fly camera, orbit / pan / zoom | done |
| 6 | Click to select (picking) | done |
| 7 | Mesh mode (mesher in background jobs) | |
| 8 | Edit → Preferences (second window) | |
| 9 | Save/load, export | |
| — | Toolbar, gizmos, G/R/S, Adjust Last Operation | done |
| later | Workspaces, a "Simple" workspace with a simpler Boolean ([ui.md](ui.md)), more shapes, materials, status bar, scripting | |

What to do in each step, file by file: [guide.md](guide.md), "What to build next".
