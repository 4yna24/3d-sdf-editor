# Code structure

The rules of the code, and the patterns every part uses.
For *where* a file is, see [map.md](map.md).

The layout follows Blender's source (2.8 and newer), made smaller. The last table maps our names
to Blender's, so Blender's code can be read as an example.

## Two rules

1. **Layers.** Each folder in `src/` is a module. A module may include modules *below* it, never above.
2. **Calling up = registration.** When lower code must run higher code, the higher code registers
   itself at startup (a struct of functions, or a class with virtual functions).

Example: `wm` draws every area, but does not know the Outliner exists. The Outliner registers an
*editor type*. `wm` calls `editor->draw_main()`, the same call for every editor.

The same pattern is used for: editor types, operators, menus, keymaps, shape types, draw engines,
and later Properties tabs.

## Modules

Top to bottom. "Uses" = what it may include. The real list is `USES` in each `src/<module>/CMakeLists.txt`.

| Module | Job | Uses |
|---|---|---|
| `app` | `main()`, calls every `register_*()`, default layout. | everything |
| `editors` | The editor types and their operators. | all below |
| `wm` | Windows, area layout, main loop, events, operators, keymaps, menus, notifiers, undo. | ui, platform, prefs, scene, props, base |
| `draw` | Draws the 3D view: engines (ray march, mesh), overlays. | gpu, scene, sdf, base |
| `io` | Save/load, export. | scene, sdf, props, base |
| `ui` | Widgets on top of ImGui. | props, gpu, base |
| `scene` | The data: objects, shapes, selection. No UI, no OpenGL. | sdf, props, base |
| `prefs` | User preferences. | props, base |
| `sdf` | SDF math only. | base |
| `props` | Property system: describe a value once, use it everywhere. | base |
| `gpu` | Thin OpenGL wrapper. | base |
| `platform` | SDL3: windows, events, OpenGL context. | base |
| `base` | Math, `Rect`, ids, log, json. | — |

Outside libraries:

- **SDL** only in `platform`. **OpenGL** only in `gpu`. **ImGui** only in `ui` (its SDL backend in `platform`).
- Editors draw with `ui::` functions, never ImGui directly.
- So replacing SDL, OpenGL or ImGui changes one module.

`tools/check_layers.py` checks all of this. It runs with `ctest`.

## Who owns what

```
main()
 ├─ Document              the open file: Scene, file path, "modified"
 ├─ Preferences
 └─ WindowManager
     ├─ UndoStack
     ├─ Workspaces[]       named layouts, each one a Screen (area tree)
     └─ Windows[]          OS windows
         ├─ top bar        a global Area: always there, cannot be split
         └─ shows one Workspace
             └─ Areas[]
                 ├─ editor     the editor shown now, with its own state
                 └─ stashed    editors shown before (switching back keeps their state)
```

- **State** lives in `main()` and `WindowManager`. Code reaches it through `Context`.
- **Types** (editor types, operators, ...) are filled once at startup, then only read. Global registries.
- Long-lived links use **ids** (`ObjectId`, area id), never pointers.

## The patterns

Each one is short. Read the header for the details.

### Context — [wm/context.hh](../src/wm/context.hh)

What every editor and operator gets: `wm`, `window`, `area`, `doc`, `prefs`, plus
`scene()`, `active_object()`, `notify()`. `wm` makes a new one for each event and each draw.

### Editor — [wm/editor.hh](../src/wm/editor.hh)

An editor implements `draw_main()`, and maybe `draw_header()`, `on_notify()`, `save_state()`.
An `EditorType` (id, label, icon, keymap, `create`) is registered once.

`wm` draws every area the same way: header with the editor type button, then `draw_header()`, then
`draw_main()`. So a new editor gets the header, the type button and resizing for free.

### Area tree — [wm/screen.hh](../src/wm/screen.hh)

A `ScreenNode` is either an area or a split (direction, ratio, two children).
`Screen::layout()` gives every node its rectangle. Dragging an edge only changes a ratio.

### Operator — [wm/operator.hh](../src/wm/operator.hh)

Every change, and every menu item or hotkey, is an operator (`"file.new"`, `"screen.area_move"`).

| Function | When |
|---|---|
| `poll` | Can it run now? No → greyed out in menus. |
| `exec` | Does the work. Menus and scripts call this. |
| `invoke` | Started by a click or key. Can read the mouse. Returns `Running` to become modal. |
| `modal` | Gets every event while running (dragging an edge). Esc → `Cancelled`. |

- Always run through `wm`: `ctx.wm.run_operator("file.new")`. `wm` checks `poll` and pushes undo.
- Clicked during drawing → queued, runs right after the frame.
- Menus and keymaps hold only operator ids.

### Menu and keymap — [wm/menu.hh](../src/wm/menu.hh), [wm/keymap.hh](../src/wm/keymap.hh)

- A menu is a list of operator ids. `"-"` is a separator, `"menu:<id>"` a submenu.
- An item may also carry args and a label (`MenuItem`): Add ▸ SDF is many items of one operator
  (`object.shape_add` with `shape = "torus"`). An operator that does not exist yet is greyed out.
- Right click menus are menus too: `draw_menu_items(ctx, id, args)` gives every item extra args
  (the clicked row).
- A keymap is a list of "key → operator id". One per editor type, plus `"Window"`.
- A menu item shows the operator's label and the hotkey found in the keymaps.

### Notifier and version — [wm/notifier.hh](../src/wm/notifier.hh)

Two tools for "something changed":

| | Notifier | Version number |
|---|---|---|
| Answers | Which areas must redraw? | What exactly must be updated (GPU, mesh)? |
| Sent by | operators: `ctx.notify({Category::Object, Action::Changed, id})` | `scene` functions, on every change |
| Read by | `editor->on_notify()` → true = redraw | draw engines (later) |

## Event order

In `WindowManager::handle_event()`. The first one that uses the event stops it.

```
1. a running modal operator      dragging an edge
2. an open menu or popup
3. an area edge                  → starts "screen.area_move"
4. the area under the mouse:
     a. a widget (ui)
     b. the editor's keymap      View3D: middle mouse → "view3d.orbit"
     c. editor->handle_event()
5. the "Window" keymap           Ctrl+Z, Ctrl+Q, Ctrl+S
```

## Example: what happens on Ctrl+Q

```
platform    SDL key → Event{KeyDown, Q, ctrl}           platform/intern/event.cc
wm          handle_event(): no modal, no popup, no edge, no widget,
            editor keymap has nothing → "Window" keymap  wm/intern/window_manager.cc
keymap      Ctrl+Q matches → "wm.quit"                  wm/intern/keymap.cc
wm          call_operator(): poll ok → exec()
wm.quit     ctx.wm.quit()                               wm/intern/wm_operators.cc
wm          run() loop ends
```

## Undo

- `UndoStack` stores **copies of the scene**. Scenes are small.
- When an operator with `undo = true` finishes (also a modal one), `wm` pushes a copy with its
  label: `WindowManager::operator_finished()`. It also remembers the operator and its args.
- Undo puts the old copy back and sends an "everything changed" notifier.
- `redo = true` on an operator: its args show in the Adjust Last Operation panel. Changing one:
  undo, `exec()` with the new args, push again (`repeat_last()`). So `exec()` must only read args;
  `invoke()` / `modal()` turn the mouse into args. The transform operators are the example.

## Threads (step 7)

- **Main thread:** events, UI, scene changes, all OpenGL.
- **Workers** (`base::ThreadPool`): mesher, CPU renderer, export.
- A job gets a **copy** of what it needs. Its result is picked up by the main loop (`wm::Jobs`).
- If the object changed meanwhile (newer version), the result is thrown away.

## Adding something new

| To add | Do this |
|---|---|
| Modifier | A struct in `scene/modifier.hh` (add it to `Modifier::Data`), a file in `scene/modifiers/` with its settings, added to `register_modifiers()` and `scene/CMakeLists.txt`. What it does: a case in `scene/intern/sdf_program.cc` (new step? an `OP_*` in `sdf.hh`, the GLSL file, `sdf::evaluate` and the shader's `map()`). The Add Modifier panel finds it by itself. |
| Shape | A `PRIM_*` number in `sdf/sdf.hh`, the formula in `sdf/glsl/sdf_library.glsl`, a case in `sdf/intern/sdf.cc`. New file `scene/shapes/<name>.cc`, add it to `shapes.hh`, `register_shapes()` and `scene/CMakeLists.txt`. |
| Editor type | New folder `editors/space_<name>/` with an `Editor` subclass and `register_type()`. Add it to `editors/CMakeLists.txt` and one line in `app/register.cc`. |
| Operator | An `OperatorType` in the module it belongs to, `register_operator()`. Changes the scene → `undo = true`. Has values worth adjusting after → `redo = true`. |
| Viewport tool | A line in `TOOLS` in `editors/space_view3d/space_view3d.cc` (id, label, gizmo parts). |
| Transform orientation | A line in `ORIENTATIONS` in `editors/transform/transform_ops.cc` (id, label, a function that gives the X, Y, Z directions). The panel's buttons follow. |
| Menu at the mouse (hotkey) | A keymap item running `wm.call_menu` with arg `name` = the menu id (Shift+A does this). |
| Menu item | Add the operator id to the menu's list (with args and a label if needed). |
| Hotkey | `keymap("Window").add_key(...)`, or the editor's keymap. |
| Preference | A field in `Preferences` + a line in `prefs::describe()`. |
| Viewport mode | `draw/engines/<name>/`: an `Engine` subclass, add it to `register_engines()`. |
| Module | New folder in `src/`, `sdfe_add_module(...)` with a `USES` list, `add_subdirectory` in the top `CMakeLists.txt`. |

## Code style

- C++20. `.cc` / `.hh`, `snake_case` file names, as in Blender.
- Types `CamelCase`. Functions and variables `snake_case`.
- Namespace = module: `scene::`, `wm::`, `editors::view3d::`.
- Scene data are plain copyable structs. Virtual functions only at extension points (`Editor`, `Engine`).
- Tests go in `<module>/tests/`, registered with `sdfe_add_tests()`.

## Blender name map

| Ours | Blender (`source/blender/...`) |
|---|---|
| `base` | `blenlib` (BLI) |
| `platform` | `intern/ghost` |
| `gpu` | `gpu` |
| `props` | `makesrna` (RNA) |
| `sdf` | none, our own |
| `scene` | `makesdna` (DNA) + `blenkernel` (BKE) |
| `prefs` | `UserDef` in DNA + `blenkernel` |
| `io` | `blenloader` + `io` |
| `ui` | `editors/interface` |
| `draw` | `draw` (DRW) |
| `wm` | `windowmanager` (WM) |
| `editors` | `editors/space_*`, `editors/object`, `editors/screen` |
| `app` | `creator` |
