# Guide: start here

A Blender-like 3D editor where shapes are SDFs (math), not triangles.
C++20, SDL3, OpenGL 3.3, Dear ImGui. About 4,000 lines so far.

## Which file to read

| File | Read it when |
|---|---|
| **guide.md** (this) | First. What works and what comes next. |
| [map.md](map.md) | You look for a file. **Every file, one line each.** |
| [code-structure.md](code-structure.md) | You want the rules: layers, editors, operators, notifiers. |
| [overview.md](overview.md) | You want the goal and the roadmap. |
| [tech-stack.md](tech-stack.md) | You want the list of libraries and techniques. |
| [ui.md](ui.md) | You work on areas, menus, Outliner, Properties. |
| [scene.md](scene.md) | You work on objects, shapes, undo, save. |
| [rendering.md](rendering.md) | You work on the viewport drawing (step 5 and later). |

## What works now

Roadmap steps 1 and 2 are done.

- A window: top bar, then 3D Viewport | Outliner / Properties.
- Drag the edge between areas. Esc while dragging puts it back.
- Each area has an editor type button. Picking a type swaps the editor.
- File and Edit menus, with hotkey text. Items that cannot run are greyed out.
- File → New, File → Quit, Ctrl+Q.
- The app sleeps when nothing happens.

- Outliner: the scene tree. Click selects, Shift+click adds.
- Properties: Blender's tab column. Object tab → Transform (location, rotation in degrees, scale) can be edited.
  Other tabs are placeholders. Tabs depend on the object type (Shape, Light, Camera).

- 3D Viewport: ray marched shapes, lit by the first Light, ground grid with X/Y axes.
  Editing in Properties updates it live. View → Fly Navigation: WASD + mouse, Q/E down/up,
  wheel = speed, Esc or click stops.

## Only 3 files matter right now

Most files are tiny stubs. To understand the program, read these three:

1. [src/app/main.cc](../src/app/main.cc): 40 lines. Startup in order.
2. [src/app/register.cc](../src/app/register.cc): every module registers its things here.
3. [src/wm/intern/window_manager.cc](../src/wm/intern/window_manager.cc): 430 lines, the biggest file.
   - `run()`: the main loop.
   - `handle_event()`: who gets each event.
   - `draw_area()`: how every area is drawn.

Then one example of each pattern:

- An editor: [src/editors/space_view3d/space_view3d.cc](../src/editors/space_view3d/space_view3d.cc)
- An operator that follows the mouse: [src/editors/screen/screen_ops.cc](../src/editors/screen/screen_ops.cc)
- A simple operator and hotkeys: [src/editors/file/file_ops.cc](../src/editors/file/file_ops.cc)

Skip `draw/`, `gpu/`, `io/` for now. They are empty until later steps.

## The one idea

Lower code never names higher code. Higher code **registers** itself at startup.

`wm` draws every area but has never heard of "Outliner". The Outliner registers an editor type.
`wm` only calls `editor->draw_main()`. The same is true for operators, menus, shapes and draw engines.

## What to build next

One step at a time. Each step ends with a working program.
List the stubs of a step: `grep -rn "TODO(roadmap 3" src`

### Step 3: data, operators, undo

| Do | Where |
|---|---|
| ~~Paths, get/set by path~~ (done: transform, shape). Next: light, material | [src/scene/intern/scene_props.cc](../src/scene/intern/scene_props.cc) |
| ~~The `props.set` operator~~ (done; undo still missing) | [src/wm/intern/wm_operators.cc](../src/wm/intern/wm_operators.cc) |
| Undo: store scene copies | [src/wm/intern/undo.cc](../src/wm/intern/undo.cc) |
| ~~`select`~~ (done), `rename`, `set_transform`, collections | [src/scene/scene.hh](../src/scene/scene.hh), [intern/scene.cc](../src/scene/intern/scene.cc) |
| `object.add`, `object.delete`, ... | [src/editors/object/object_ops.cc](../src/editors/object/object_ops.cc) |
| Add menu: one `object.add` per shape | [src/editors/space_view3d/space_view3d.cc](../src/editors/space_view3d/space_view3d.cc) |

### Step 4: Outliner and Properties

| Do | Where |
|---|---|
| `ui::property()`: float and vec3 done; bool, int, color, enum next | [src/ui/widgets.hh](../src/ui/widgets.hh) |
| ~~Tree, click to select~~ (done). Double click to rename | [src/editors/space_outliner/](../src/editors/space_outliner/) |
| ~~Tab column, Object tab, Shape tab~~ (done). Fill Light, Material | [src/editors/space_properties/](../src/editors/space_properties/) |

### Later steps

| Step | Where |
|---|---|
| 5. ~~Viewport drawing, fly camera~~ (done). Still: orbit camera, selection outline, shadows | `draw/engines/raymarch/`, `editors/space_view3d/` |
| 6. Click to select | `sdf/raycast.hh`, `view3d.select` in the View3D keymap |
| 7. Mesh mode | `sdf/mesher.hh`, `base/thread_pool.hh`, `wm/jobs.hh`, `draw/engines/mesh/` |
| 8. Preferences | `prefs/intern/prefs.cc`, `space_preferences/`, a second window |
| 9. Save, load, export | `io/`, `editors/file/file_ops.cc` |

## Known shortcuts in the code

Fine for now. Fix them when a step needs it.

- All events go to the first window (`handle_event`). A second window needs this fixed.
- ImGui is set up for one window only (`open_window`).
- Workspace tabs do nothing when clicked (`space_topbar.cc`).
- Editor icons are short text ("3D", "OL").
- `file.new` and `wm.quit` do not ask about unsaved changes.

## Build and test

See the [README](../README.md). `ctest --test-dir build` must always pass.
It runs the module tests and `tools/check_layers.py`.

## Keep these docs right

When a file moves or a step is done: update [map.md](map.md) and "What works now" above.
