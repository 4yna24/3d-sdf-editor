# Guide: start here

A Blender-like 3D editor where shapes are SDFs (math), not triangles.
C++20, SDL3, OpenGL 3.3, Dear ImGui. About 11,000 lines so far.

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

Roadmap steps 1, 2, 3, 5 and 6 are done; step 4 mostly.

- A window: top bar, then 3D Viewport | Outliner / Properties.
- Drag the edge between areas. Esc while dragging puts it back.
- Each area has an editor type button. Picking a type swaps the editor.
- File and Edit menus, with hotkey text. Items that cannot run are greyed out.
- File → New, File → Quit, Ctrl+Q.
- The app sleeps when nothing happens.

- Outliner: the scene tree, sorted by name (collections first). Click selects, Shift+click adds.
  The eye at the end of a row hides the object in the viewport (a Boolean still uses it).
  Click a collection: new objects go there. Double click renames (Enter / click away keeps,
  Esc cancels; a taken name gets ".001"). Right click: Copy, Paste (greyed out, not written yet),
  Duplicate, Delete, Select, Deselect, Rename; on a collection: New Collection, Rename, Delete;
  on empty space: New Collection. Drag objects or collections onto a collection to move them in,
  onto empty space to move them to the Scene Collection.
- Properties: Blender's tab column. Object tab → Transform (location, rotation in degrees, scale) can be edited.
  Other tabs are placeholders. Tabs depend on the object type (Shape, Light, Camera).

- 3D Viewport: ray marched shapes, lit by the first Light, ground grid with X/Y axes.
  Editing in Properties updates it live. Selected objects are tinted orange (active: lighter).
- Viewport mouse, as in Blender: middle drag orbits around the pivot, Shift+middle drag pans
  (up/down/left/right only), wheel zooms toward the pivot, Numpad . (or .) frames the selection
  and makes it the pivot. Left click selects; click again at the same place for the object
  behind it. Shift+click adds (on the active one: removes). Click on nothing clears.
- Toolbar on the left of the viewport: Select, Move, Rotate, Scale, Transform. The tool picks the
  gizmo (arrows, rings, small cubes; X red, Y green, Z blue). Drag a handle: along that global axis,
  release confirms, right click cancels. Clicking still selects with every tool.
- G / R / S: move, rotate, scale in the view plane, following the mouse. Click or Enter confirms,
  right click or Esc cancels. X / Y / Z while moving locks to that axis (a line shows it); the
  same key again unlocks.
- Shift+A in the viewport: the Add menu at the mouse.
- Undo works (Ctrl+Z, Ctrl+Shift+Z): scene copies, selection changes included, as in Blender.
  A dragged number is one step. After Move / Rotate / Scale, the **Adjust Last Operation** panel
  (bottom left) can change the values and the Orientation (Global / View); that stays the same
  one undo step. Add menu: SDF ▸ 18 shapes (Inigo Quilez's formulas),
  Light ▸ Point, Sun. X / Delete deletes, Shift+D duplicates (viewport and Outliner).

- Properties → Modifiers tab (SDF shapes): **Add Modifier** opens a panel with one column per
  category. Boolean (Intersect / Union / Difference with an Object or a Collection, **Blend** for a
  smooth joint), Round, Solidify. Each modifier is a panel: open/close, show in viewport, name,
  `v` menu (Duplicate, Move to First / Last / Up / Down), `X` deletes. The stack runs top to bottom.
  As in Blender, the other object of a Boolean stays drawn: hide it with the eye. Hidden or not,
  its whole result (with its own modifiers) is used, so B ∪ A, then C ∪ B gives C all three.
  View → Fly Navigation: WASD + mouse, Q/E down/up, wheel = speed, Esc or click stops.

## Only 3 files matter right now

Some files are still stubs (`draw/`'s mesh engine, `io/`, preferences). To understand the program, read these three:

1. [src/app/main.cc](../src/app/main.cc): 40 lines. Startup in order.
2. [src/app/register.cc](../src/app/register.cc): every module registers its things here.
3. [src/wm/intern/window_manager.cc](../src/wm/intern/window_manager.cc): 430 lines, the biggest file.
   - `run()`: the main loop.
   - `handle_event()`: who gets each event.
   - `draw_area()`: how every area is drawn.

Then one example of each pattern:

- An editor: [src/editors/space_view3d/space_view3d.cc](../src/editors/space_view3d/space_view3d.cc)
- An operator that follows the mouse: [src/editors/screen/screen_ops.cc](../src/editors/screen/screen_ops.cc),
  [view3d_navigate.cc](../src/editors/space_view3d/view3d_navigate.cc) (orbit, pan)
- A simple operator and hotkeys: [src/editors/file/file_ops.cc](../src/editors/file/file_ops.cc)

Skip `draw/`, `gpu/`, `io/` for now. They are empty until later steps.

## The one idea

Lower code never names higher code. Higher code **registers** itself at startup.

`wm` draws every area but has never heard of "Outliner". The Outliner registers an editor type.
`wm` only calls `editor->draw_main()`. The same is true for operators, menus, shapes and draw engines.

## What to build next

One step at a time. Each step ends with a working program.
List the stubs of a step: `grep -rn "TODO(roadmap 7" src` (steps 4, 5, 7, 8, 9 still have some)

### Step 3: data, operators, undo

| Do | Where |
|---|---|
| ~~Paths, get/set by path~~ (done: object, transform, shape, modifiers). Next: light, material | [src/scene/intern/scene_props.cc](../src/scene/intern/scene_props.cc) |
| ~~The `props.set` operator~~ (done, with undo: one step per drag) | [src/wm/intern/wm_operators.cc](../src/wm/intern/wm_operators.cc) |
| ~~Undo: store scene copies, Adjust Last Operation panel~~ (done) | [src/wm/intern/undo.cc](../src/wm/intern/undo.cc), [window_manager.cc](../src/wm/intern/window_manager.cc) |
| ~~`select`, `rename`, collections, `set_transform`~~ (done) | [src/scene/scene.hh](../src/scene/scene.hh), [intern/scene.cc](../src/scene/intern/scene.cc) |
| ~~`object.shape_add`, `object.light_add`, `object.delete`, `object.duplicate`, `object.rename`~~ (done). Next: `object.copy`, `object.paste` | [src/editors/object/object_ops.cc](../src/editors/object/object_ops.cc) |
| ~~Add menu: one item per shape, Shift+A opens it at the mouse~~ (done) | [src/editors/space_view3d/space_view3d.cc](../src/editors/space_view3d/space_view3d.cc) |

### Step 4: Outliner and Properties

| Do | Where |
|---|---|
| `ui::property()`: float and vec3 done; bool, int, color, enum next | [src/ui/widgets.hh](../src/ui/widgets.hh) |
| ~~Tree, click to select, double click to rename, right click menus, drag and drop, eye icon~~ (done). Next: eye on collections | [src/editors/space_outliner/](../src/editors/space_outliner/) |
| ~~Tab column, Object tab, Shape tab~~ (done). Fill Light, Material | [src/editors/space_properties/](../src/editors/space_properties/) |

### Later steps

| Step | Where |
|---|---|
| — | ~~Modifiers: Boolean, Round, Solidify~~ (done). Next: deform modifiers (Mirror, Array, Twist, Bend) need a point stack in the program | `scene/modifiers/`, `scene/intern/sdf_program.cc`, `sdf/` |
| — | A simpler Boolean and a "Simple" workspace for new users. Plan: [scene.md](scene.md), "A simpler Boolean"; [ui.md](ui.md), "Simple workspace" | `scene/intern/sdf_program.cc` (`emit_join`), a new `space_layers/` |
| 5. ~~Viewport drawing, fly camera, orbit / pan / zoom / frame~~ (done). Still: selection outline (a tint now), exact bounds for framing, numpad views, shadows | `draw/engines/raymarch/`, `editors/space_view3d/` |
| — | ~~Toolbar, gizmos, G/R/S, X/Y/Z lock, Global / View orientation~~ (done). Next: Shift+X (lock a plane), typed numbers, Local orientation, Shift+D starts a move | `editors/transform/transform_ops.cc`, `editors/space_view3d/view3d_gizmo.cc` |
| 6. ~~Click to select, click again for the one behind~~ (done). Still: lights (by their icon) | `sdf/raycast.hh`, `editors/space_view3d/view3d_select.cc` |
| 7. Mesh mode | `sdf/mesher.hh`, `base/thread_pool.hh`, `wm/jobs.hh`, `draw/engines/mesh/` |
| 8. Preferences | `prefs/intern/prefs.cc`, `space_preferences/`, a second window |
| 9. Save, load, export | `io/`, `editors/file/file_ops.cc` |

## Known shortcuts in the code

Fine for now. Fix them when a step needs it.

- All events go to the first window (`handle_event`). A second window needs this fixed.
- ImGui is set up for one window only (`open_window`).
- Workspace tabs do nothing when clicked (`space_topbar.cc`).
- A running transform keeps its state in one static struct (`transform_ops.cc`): only one modal
  operator runs at a time. Blender keeps it in the operator instead.
- Some operators that change the scene push no undo step (e.g. making a collection active). After
  one of those, the Adjust Last Operation panel would undo it too. Give them `undo = true` when it matters.
- Editor icons are short text ("3D", "OL").
- `file.new` and `wm.quit` do not ask about unsaved changes.

## Build and test

See the [README](../README.md). `ctest --test-dir build` must always pass.
It runs the module tests and `tools/check_layers.py`.

## Keep these docs right

When a file moves or a step is done: update [map.md](map.md) and "What works now" above.
