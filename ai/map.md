# Map: where is what

Every file in the project, one line each.
**Bold** = has real code. *stub* = an empty placeholder with a `TODO(roadmap N)`.

Each module is one folder in `src/`. Inside it:
`<name>.hh` = public header (others include it), `intern/` = private code, `tests/` = tests.

## "I want to change ..." → open this

| I want to change ... | Open |
|---|---|
| What happens at startup | [app/main.cc](../src/app/main.cc) |
| Which editors, operators, shapes exist | [app/register.cc](../src/app/register.cc) |
| The starting area layout (72% / 40% splits) | [app/default_layout.cc](../src/app/default_layout.cc) |
| The main loop, who gets an event, how areas are drawn | [wm/intern/window_manager.cc](../src/wm/intern/window_manager.cc) |
| How areas are sized, finding the edge under the mouse | [wm/intern/screen.cc](../src/wm/intern/screen.cc) |
| Dragging an area edge | [editors/screen/screen_ops.cc](../src/editors/screen/screen_ops.cc) |
| The File / Edit menus (their items) | [editors/space_topbar/space_topbar.cc](../src/editors/space_topbar/space_topbar.cc) |
| How a menu is drawn (labels, hotkey text, greyed out) | [wm/intern/menu.cc](../src/wm/intern/menu.cc) |
| A hotkey (Ctrl+Q, Ctrl+Z) | [wm/intern/wm_operators.cc](../src/wm/intern/wm_operators.cc) |
| A hotkey (Ctrl+N, Ctrl+S) | [editors/file/file_ops.cc](../src/editors/file/file_ops.cc) |
| What the 3D Viewport header shows, when it renders | [editors/space_view3d/space_view3d.cc](../src/editors/space_view3d/space_view3d.cc) |
| Fly mode keys and speed | [editors/space_view3d/view3d_fly.cc](../src/editors/space_view3d/view3d_fly.cc) |
| The tools in the viewport toolbar (Select, Move, ...) | [editors/space_view3d/space_view3d.cc](../src/editors/space_view3d/space_view3d.cc), `TOOLS` |
| How gizmo handles look, their size, colors | [editors/space_view3d/view3d_gizmo.cc](../src/editors/space_view3d/view3d_gizmo.cc) |
| How G / R / S and gizmo drags move things, confirm, cancel, X/Y/Z lock | [editors/transform/transform_ops.cc](../src/editors/transform/transform_ops.cc) |
| Transform orientations (Global, View; add more) | [editors/transform/transform_ops.cc](../src/editors/transform/transform_ops.cc), `ORIENTATIONS` |
| Shift+A, or another menu at the mouse | `wm.call_menu` in [wm/intern/wm_operators.cc](../src/wm/intern/wm_operators.cc); the key in [space_view3d.cc](../src/editors/space_view3d/space_view3d.cc) |
| Undo steps, the Adjust Last Operation panel | [wm/intern/window_manager.cc](../src/wm/intern/window_manager.cc) (`operator_finished`, `repeat_last`, `draw_last_operator_panel`), [wm/intern/undo.cc](../src/wm/intern/undo.cc) |
| Orbit, pan, zoom, Frame Selected (keys, speed) | [editors/space_view3d/view3d_navigate.cc](../src/editors/space_view3d/view3d_navigate.cc) |
| Click to select, cycling through objects behind | [editors/space_view3d/view3d_select.cc](../src/editors/space_view3d/view3d_select.cc) |
| How a ray finds objects (picking) | [sdf/intern/raycast.cc](../src/sdf/intern/raycast.cc) |
| The selection tint color | [raymarch.frag.glsl](../src/draw/engines/raymarch/shaders/raymarch.frag.glsl), `SELECTED_COLOR` |
| The Outliner eye icon | [editors/space_outliner/space_outliner.cc](../src/editors/space_outliner/space_outliner.cc), `draw_object()`; drawn by `eye_toggle()` in [ui/intern/widgets.cc](../src/ui/intern/widgets.cc) |
| How Boolean modifiers join objects | [scene/intern/sdf_program.cc](../src/scene/intern/sdf_program.cc), `emit_join()` |
| The viewport camera (start position, field of view) | [editors/space_view3d/camera.cc](../src/editors/space_view3d/camera.cc) |
| How shapes look in the viewport (light, grid, colors) | [draw/engines/raymarch/shaders/raymarch.frag.glsl](../src/draw/engines/raymarch/shaders/raymarch.frag.glsl) |
| Colors and spacing of the UI | [ui/intern/theme.cc](../src/ui/intern/theme.cc) |
| A button, label or menu widget | [ui/intern/widgets.cc](../src/ui/intern/widgets.cc) |
| What objects hold (name, transform, shape) | [scene/object.hh](../src/scene/object.hh) |
| The default scene (sphere + light) | [scene/intern/document.cc](../src/scene/intern/document.cc) |
| A shape's numbers (radius, size) | [scene/shapes/](../src/scene/shapes/) |
| The viewport Add menu (SDF ▸, Light ▸) | [editors/space_view3d/space_view3d.cc](../src/editors/space_view3d/space_view3d.cc), `register_add_menus()` |
| Outliner right click menus (add an item) | [editors/space_outliner/space_outliner.cc](../src/editors/space_outliner/space_outliner.cc), `register_type()` |
| Collections, unique names, moving objects | [scene/intern/scene.cc](../src/scene/intern/scene.cc) |
| What a modifier does to the shape | [scene/intern/sdf_program.cc](../src/scene/intern/sdf_program.cc) |
| A modifier's settings (Blend, Thickness) | [scene/modifiers/](../src/scene/modifiers/) |
| The Modifiers tab, the Add Modifier panel | [editors/space_properties/properties_modifiers.cc](../src/editors/space_properties/properties_modifiers.cc) |
| Which properties an object has (Transform, ...) | [scene/intern/scene_props.cc](../src/scene/intern/scene_props.cc) |
| A Properties tab, or when it is shown | [editors/space_properties/space_properties.cc](../src/editors/space_properties/space_properties.cc) |
| How a number field looks (degrees, "m") | [ui/intern/widgets.cc](../src/ui/intern/widgets.cc), `property()` |
| A shape's formula | [sdf/glsl/sdf_library.glsl](../src/sdf/glsl/sdf_library.glsl) |
| SDL keys / mouse → our `Event` | [platform/intern/event.cc](../src/platform/intern/event.cc) |
| Window creation, OpenGL context | [platform/intern/platform.cc](../src/platform/intern/platform.cc) |
| Which library a module may use | that module's `CMakeLists.txt` (`USES` list) |
| A downloaded library or its version | [extern/CMakeLists.txt](../extern/CMakeLists.txt) |

## One frame, with file locations

```
main()                                   app/main.cc
 ├─ platform::init()                     platform/intern/platform.cc
 ├─ app::register_all()                  app/register.cc   (fills every registry)
 ├─ scene::new_document()                scene/intern/document.cc
 ├─ wm.open_window()                     wm/intern/window_manager.cc
 └─ wm.run()                             wm/intern/window_manager.cc
      loop:
      1. platform::wait_event / poll_event     platform/intern/platform.cc
      2. handle_event(e)                       window_manager.cc
           modal operator → open menu → area edge → widget → editor keymap → editor → "Window" keymap
           a keymap hit → call_operator()      window_manager.cc → the operator's file
      3. jobs_.collect_finished()              wm/jobs.hh (stub)
      4. send_notifiers()  → editor->on_notify()
      5. draw(win)                             window_manager.cc
           screen->layout()                    wm/intern/screen.cc
           draw_area(): header + type button + editor->draw_header() + editor->draw_main()
                        + the Adjust Last Operation panel (in the area the operator ran in)
           draw_popup_menu()   a menu opened at the mouse (Shift+A)
           run_queued()   operators clicked in menus run here, after the frame
```

## Modules, top to bottom

A module may only include modules below it. See [code-structure.md](code-structure.md).

### app — `src/app/`

| File | What is in it |
|---|---|
| **main.cc** | `main()`: init, register, open window, `run()`, shut down. |
| **register.cc** | `register_all()`: one line per module. Order = order in the editor type button. |
| **default_layout.cc** | `default_layout()`: Viewport \| (Outliner / Properties). |
| app.hh | Declares the two functions above. |

### editors — `src/editors/`

One folder per editor type (`space_*`) or operator group.

| File | What is in it |
|---|---|
| **screen/screen_ops.cc** | `screen.area_move` (modal: drag edge, Esc undoes), `screen.space_type_set`. |
| **space_topbar/space_topbar.cc** | Top bar editor. Registers the File and Edit menus. Draws workspace tabs (not clickable yet). |
| **space_view3d/space_view3d.cc** | 3D Viewport editor: View menu, Ray march \| Mesh switch, toolbar (`TOOLS`, `wm.tool_set_by_id`). Owns its camera, tool, engine and image; renders only when something changed. `viewport_camera()`, `viewport_gizmo_parts()`. |
| **space_view3d/camera.hh/.cc** | `ViewportCamera`: position, yaw, pitch, fov, distance to the pivot → view and projection matrix. `orbit/pan/zoom/frame`, `to_screen/ray/pixel_size`. Not a scene object. |
| **space_view3d/view3d_fly.cc** | `view3d.fly`: modal operator, WASD + mouse, uses Timer events. |
| **space_view3d/view3d_navigate.cc** | `view3d.orbit` (middle drag), `view3d.pan` (Shift+middle), `view3d.zoom` (wheel), `view3d.view_selected` (Numpad . and .). |
| **space_view3d/view3d_select.cc** | `view3d.select`: left click → `sdf::raycast_all` → `object.select`. Click again: the object behind. |
| **space_view3d/view3d_gizmo.cc** | The transform gizmo: handles, hit test, drawing; the axis-lock line. `view3d.gizmo`: a press on a handle starts the transform operator along that axis. |
| **transform/transform_ops.cc** | `transform.translate/rotate/resize` (G, R, S; also started by the gizmo): modal, Enter/click confirms, right click/Esc cancels, X/Y/Z locks an axis. `ORIENTATIONS` (Global, View): args are in the orientation's axes. `constraint_line()` for the viewport. Shown in the Adjust Last Operation panel. |
| space_view3d/view3d_intern.hh | Shared inside the folder: `viewport_camera(area)`, the `register_*_operator(s)()`. |
| **file/file_ops.cc** | `file.new` works. `file.open/save/save_as` are greyed out. Export submenu. Ctrl+N/O/S. |
| **space_outliner/space_outliner.cc** | Collection tree sorted by name. Click selects, double click renames, right click menus (`OUTLINER_MT_*`), drag and drop, eye icon (`props.set` on `objects/<id>/visible`). `outliner.item_rename`. |
| **space_outliner/outliner_ops.cc** | `outliner.collection_new/delete/rename/activate/move`. |
| space_outliner/outliner_intern.hh | Shared inside the folder: `register_operators()`. |
| **space_properties/properties_modifiers.cc** | Modifiers tab: Add Modifier panel (columns from the registry), one panel per modifier, its `v` menu. |
| space_properties/properties_intern.hh | Shared in the folder: `draw_struct()`, `set_value()`. |
| **space_properties/space_properties.cc** | Tab registry (`register_tab`), tab column, Object tab (Transform), Shape tab (radius, size). Other tabs are placeholders. |
| space_preferences/space_preferences.cc | *stub* (step 8). Also `preferences.show` (greyed out). |
| **object/object_modifier.cc** | `object.modifier_add/remove/copy/move_up/move_down/move_to_index` (by modifier name, on the active object). |
| **object/object_ops.cc** | `object.select/deselect`, `object.shape_add` (arg `shape`), `object.light_add` (arg `type`), `object.delete`, `object.duplicate`, `object.rename`, `object.move_to_collection`. X, Delete, Shift+D. |
| `*.hh` next to each | Only `register_type()` or `register_operators()`. `space_view3d.hh` also has `viewport_camera()` (transform uses it). |

### wm — `src/wm/` (window manager, the heart of the UI)

| Header | Code | What is in it |
|---|---|---|
| **window_manager.hh** | **intern/window_manager.cc** | `WindowManager`: `run()` (also sends Timer events to a modal operator), `handle_event()`, `run_operator()`, `invoke_operator()`, `call_operator()`, `operator_finished()` (undo push, one step per drag), `undo/redo/repeat_last()`, `call_menu()`, `send_notifiers()`, `draw()`, `draw_area()`, `draw_last_operator_panel()`, `draw_popup_menu()`. |
| **screen.hh** | **intern/screen.cc** | `Area`, `ScreenNode` (split tree), `Screen::layout/area_at/split_at`, `Workspace`, `make_split/make_area`. |
| **editor.hh** | **intern/editor.cc** | `Editor` (base class of every editor), `EditorType`, its registry. |
| **operator.hh** | **intern/operator.cc** | `OperatorType` (`poll/exec/invoke/modal`, `undo`, `redo` = show in the Adjust Last Operation panel, `modal_timer`), `Result`, its registry. |
| **keymap.hh** | **intern/keymap.cc** | `Keymap`, `KeymapItem` (key → operator id), `shortcut_text()`. |
| **menu.hh** | **intern/menu.cc** | `MenuType`, `MenuItem` (operator id + args + label), `draw_menu()`, `draw_menu_items()` (right click menus). |
| **context.hh** | **intern/context.cc** | `Context`: what every editor and operator gets. |
| **notifier.hh** | — | `Notifier {Category, Action, id}`. |
| **wm_operators.hh** | **intern/wm_operators.cc** | `wm.quit`, `edit.undo`, `edit.redo`, `screen.redo_last` (the panel changed a value), `wm.call_menu` (a menu at the mouse), `props.set` (every value change), the "Window" keymap. |
| **undo.hh** | **intern/undo.cc** | `UndoStack`: scene copies, `reset/push` (merge)`/undo/redo`, max 64 steps. |
| jobs.hh | — | *stub* (step 7): background jobs. |
| tests/test_screen.cc | | Layout fills the screen; edges can be found and moved. |
| tests/test_undo.cc | | Undo, redo, a new step drops the undone ones, merged pushes. |

### draw — `src/draw/` (3D view drawing)

| File | What is in it |
|---|---|
| **engine.hh**, **intern/engine.cc** | `Engine` interface, `EngineType` registry, `register_engines()`. The registry works: the viewport switch reads it. |
| **engines/raymarch/raymarch_engine.cc** | Compiles the shader, sets its uniforms, draws one full-screen triangle into the viewport image. |
| **engines/raymarch/shaders/raymarch.frag.glsl** | The ray marcher: `map()` runs the program steps (same as `sdf::evaluate`), march, normal, light, ground grid. Glued after `sdf_library.glsl` by CMake. |
| engines/mesh/ | *stub* (step 7). `available()` = false, so the viewport shows a note. |
| **gpu_scene.hh**, **intern/gpu_scene.cc** | `sdf_program()` → two uniform buffers (shapes: std140, max 96; steps: max 512, each OUTPUT carries the selection state), and the first light. |
| overlay/ | *stub*: light icons, selection outline. (The grid is in the ray march shader for now.) |
| **view.hh** | `View`: view + projection matrix, size, camera position. |

### io — `src/io/`

| File | What is in it |
|---|---|
| io.hh, intern/scene_file.cc | *stub* (step 9): `save_scene()`, `load_scene()`. |

### ui — `src/ui/` (the only module that includes ImGui)

| Header | Code | What is in it |
|---|---|---|
| **ui.hh** | **intern/ui.cc** | `init`, `begin_frame/end_frame`, `header_height()`, `wants_mouse()`, `dragging_widget()`, `popup_open()`, cursor. |
| **widgets.hh** | **intern/widgets.cc** | `begin_header/begin_region`, labels, `button`, `toggle`, `begin_menu/menu_item`, `begin_tree/tree_item`, `eye_toggle`, `toolbar`, `begin/end_overlay_panel`, `open_popup/begin_popup/end_popup`, `draw_polyline/draw_convex` (gizmos), `mouse_position`, `item_clicked/item_double_clicked`, `begin_context_menu`, `rename_field`, `drag_source/drop_target`, `empty_space`, `panel`, `begin_column`, `property()` (widget from a description). |
| **theme.hh** | **intern/theme.cc** | Colors and sizes. |

### scene — `src/scene/` (the data, no UI, no OpenGL)

| Header | Code | What is in it |
|---|---|---|
| **modifier.hh** | **intern/object_modifier.cc** | `Modifier` (name, show_viewport, show_expanded, data), `BooleanModifier`, `SolidifyModifier`, `RoundModifier`. Code: add/remove/move/duplicate, `boolean_operands`, `uses_object` (loops). |
| **modifier_type.hh** | **intern/modifier_type.cc** | `ModifierType` registry (label, category, settings desc), `register_modifiers()`, `new_modifier()`, `modifier_desc()`. |
| **modifiers/*.cc** | | One modifier type each: boolean, round, solidify. |
| **object.hh** | (intern/scene.cc) | `Object`, `Transform` (location, rotation, scale: 3 numbers each), `matrix()`, `SdfShape`, `Light`, `Camera`. |
| **scene_props.hh** | **intern/scene_props.cc** | Property descriptions of scene data (`object_desc`: visible; `transform_desc`), paths (`objects/2`, `objects/2/transform`, `objects/2/shape`), `resolve()`, `set_property()`. |
| **scene.hh** | **intern/scene.cc** | `Scene`, `Collection` (with id), `Selection`, add/remove/duplicate/rename objects, `set_transform`, unique names, add/remove/rename/move collections, `move_object`, `select/deselect/is_selected`. |
| **document.hh** | **intern/document.cc** | `Document` (scene + file path), `new_document()`. |
| **shape_type.hh** | **intern/shape_type.cc** | `ShapeType` registry, `register_shapes()`, `link_params()` (gives shape numbers get/set), `new_shape()`. |
| **sdf_program.hh** | **intern/sdf_program.cc** | `sdf_program(scene)`: visible shapes and their modifiers → `sdf::Program` steps, one OUTPUT per visible object. `emit_join()`: the one place objects are joined. |
| **shapes/*.cc** | | One shape type each (18: sphere, box, round box, box frame, ellipsoid, cylinder, cone, round cone, capsule, torus, capped torus, link, hexagonal and triangular prism, octahedron, pyramid, cut sphere, hollow sphere). `shapes/shapes.hh` lists them. |
| tests/test_scene.cc | | Default document, select, remove, set by path, transform matrix, uneven scale, unique names, collections, every shape, Booleans (hidden operand, chains, loops, collections). |

### prefs — `src/prefs/`

| File | What is in it |
|---|---|
| prefs.hh, intern/prefs.cc | `Preferences` (only `ui_scale` now), `describe()`. `load/save` are *stub* (step 8). |

### sdf — `src/sdf/` (SDF math only)

| File | What is in it |
|---|---|
| **sdf.hh**, **intern/sdf.cc** | `Primitive`, `OpCode`, `Instruction`, `Program`, `evaluate()` (the stack calculator; also for a part of the steps), `distance()`. sdf.cc compiles the GLSL file as C++. |
| **glsl/sdf_library.glsl** | `smooth_min/max`, `combine()` (union, difference, intersect with blend). One `sd_*` per shape (Inigo Quilez), `sd_primitive()` (the type switch, turns Y-up formulas to Z-up). Shared by CPU and GPU. |
| **raycast.hh**, **intern/raycast.cc** | `raycast_all()`: every object on a ray, nearest first (each object marched on its own). Picking. |
| mesher.hh | *stub* (step 7). |
| tests/test_sdf.cc | Sphere, box, empty program, every shape inside/outside, shapes stand on Z, raycast. |

### props — `src/props/` (property system, like Blender's RNA)

| File | What is in it |
|---|---|
| **props.hh**, **intern/props.cc** | `PropertyDesc` (name, type, range, enum `items`, `pointer_type`, `visible`, `get`/`set`), `StructDesc` + `add_member()`, `add_enum()`, `Ref` (data + description), `Values`, `clamp()`. |
| tests/test_props.cc | |

### gpu — `src/gpu/` (the only module that calls OpenGL)

| File | What is in it |
|---|---|
| **gpu.hh**, **intern/gpu.cc** | `init()` (loads OpenGL with glad), `clear()`, `set_viewport()`, `draw_fullscreen_triangle()`. |
| **shader.hh**, **intern/shader.cc** | `Shader`: compile + link (logs GLSL errors), set uniforms. |
| **buffer.hh**, **intern/buffer.cc** | `UniformBuffer`: upload, bind. |
| **texture.hh**, **framebuffer.hh**, **intern/framebuffer.cc** | `Texture`, `Framebuffer` (an offscreen image). |

### platform — `src/platform/` (the only module that uses SDL)

| File | What is in it |
|---|---|
| **platform.hh**, **intern/platform.cc** | SDL init, windows, `wait_event/poll_event`, `gl_loader()`, `set_mouse_captured()`, ImGui's SDL backend. |
| **event.hh**, **intern/event.cc** | Our `Event` (with `mouse_delta`, `dt` for Timer), `Key` (letters, Esc, ..., `.` and Numpad `.`), `MouseButton`. SDL event → `Event`. `key_name()`. |
| intern/sdl_event.hh | Private: `event_from_sdl()`. |

### base — `src/base/` (small helpers, used by all)

| File | What is in it |
|---|---|
| **math.hh** | `vec2/3/4`, `mat3/4`, `quat` from GLM. |
| **rect.hh** | `Rect`: `contains`, `inset`, `cut_top`. |
| **id.hh** | `Id`, `NO_ID`. |
| **json.hh** | `base::json` (nlohmann). |
| **log.hh**, **intern/log.cc** | `log_info/log_warning/log_error`. |
| thread_pool.hh | *stub* (step 7). |
| tests/test_rect.cc | |

## Outside `src/`

| File | What is in it |
|---|---|
| [CMakeLists.txt](../CMakeLists.txt) | Top build: adds every module, bottom to top. |
| [cmake/sdfe_module.cmake](../cmake/sdfe_module.cmake) | `sdfe_add_module()`, `sdfe_add_tests()`, `sdfe_embed_text()` (puts shader files into the program). |
| [cmake/doctest_main.cc](../cmake/doctest_main.cc) | `main()` for the test programs. |
| [extern/CMakeLists.txt](../extern/CMakeLists.txt) | Outside libraries. Uses the system copy if installed, else downloads it. |
| [tools/check_layers.py](../tools/check_layers.py) | Fails if a module includes something not in its `USES` list. Runs with `ctest`. |

## Find things fast

```sh
grep -rn "TODO(roadmap 3" src        # everything for one roadmap step
grep -rn '"file.new"' src            # where an operator is defined and used
grep -rn "register_type" src/app     # every editor that is registered
```
