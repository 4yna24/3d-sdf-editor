# User interface

The layout follows Blender 2.8+. The names are Blender's too, so Blender's manual helps.

**Status:** areas, edges, type button, top bar menus, Outliner, Properties, viewport navigation and click to select work.
**Code:** layout in `src/wm/` ([screen.hh](../src/wm/screen.hh)), editors in `src/editors/space_*/`,
widgets in `src/ui/`. How it is coded: [code-structure.md](code-structure.md).

```
┌──────────────────────────────────────────────────────────────────────┐
│ File  Edit │ Layout │                                     (top bar)   │
├──────────────────────────────────────────────┬───────────────────────┤
│ [▼] View  Add               [Ray march|Mesh] │ [▼]                   │
│                                              │ ▾ Scene Collection    │
│                3D view                       │     Sphere            │
│                                              │     Light             │
│                                              ├───────────────────────┤
│                                              │ [▼]                   │
│                                              │ [O] ▾ Transform       │
│                                              │ [S]   Location 0 0 1  │
│                                              │     ▾ Sphere          │
│                                              │       Radius  1.0     │
└──────────────────────────────────────────────┴───────────────────────┘
```

## Words

| Word | Meaning |
|---|---|
| **Window** | An OS window. One at start; Preferences opens a second (step 8). |
| **Top bar** | Menus (File, Edit) and workspace tabs. A *global area*: cannot be split. |
| **Workspace** | A named layout, shown as a tab ("Layout"). |
| **Screen** | The layout of one workspace: everything below the top bar. |
| **Area** | One rectangle. Areas never overlap and always fill the screen. |
| **Region** | Part of an area: header and main. The viewport's toolbar sits over its main part for now. Later sidebar (N). |
| **Editor** | What an area shows. Any area can show any editor. |

## Areas

The screen is a tree of splits (built in [default_layout.cc](../src/app/default_layout.cc)):

```
Split (left | right, 72%)
 ├─ 3D Viewport
 └─ Split (top / bottom, 40%)
     ├─ Outliner
     └─ Properties
```

- Dragging an edge changes the split's ratio. **Works.**
- Every area: a header with the editor type button `[▼]`, then the editor's own header part, then the main region.
- Switching an area to another type and back keeps the old editor's state.
- Later: split / join (right click an edge), maximise (Ctrl+Space), move an area to its own window.

The layout is our own code. ImGui only draws inside areas. ImGui docking is not used.

## Editors

### 3D Viewport — `editors/space_view3d/`

- Header: `View`, `Add` menus. Mode switch `Ray march | Mesh` on the right (one per viewport). **Works.**
- Add: `SDF ▸` every registered shape (grouped by separators), `Light ▸` Point, Sun. Hovering a
  submenu opens it. New objects go into the active collection, at the origin, and become selected. **Works.**
- X / Delete deletes the selection, Shift+D duplicates it. **Works.**
- Shift+A: the Add menu at the mouse (`wm.call_menu`, any registered menu can be opened so). **Works.**
- Left click selects, Shift+click adds (on the active object: removes), empty space clears.
  Click again at the same place: the object behind. **Works.**
- Middle mouse orbits, Shift+middle pans, wheel zooms, Numpad `.` (or `.`) frames. **Works.**
  Numpad views later. Details: [rendering.md](rendering.md), "Viewport camera".
- Draws grid and axes, selected objects tinted orange. Later: light icons, selection outline.

**Toolbar and gizmos** (Blender's T region and transform gizmo). **Works.**

```
┌────────────┐
│ Select     │   default: no gizmo
│ Move       │   arrows along global X Y Z
│ Rotate     │   a ring around each axis
│ Scale      │   short lines with small cubes
│ Transform  │   all three
└────────────┘
```

- The tool only picks the gizmo. Clicking off a handle selects, with every tool.
- Press on a handle and drag: move / rotate / scale along that global axis. Release confirms,
  right click cancels (all back). X red, Y green, Z blue; the handle under the mouse lights up.
- G / R / S: the same in the view plane, following the mouse. Click or Enter confirms,
  right click or Esc cancels.
- X / Y / Z while moving: lock to that axis of the orientation, shown as a line in the axis
  color. The same key again unlocks. (Blender cycles Global → Local → off; we have no Local yet.)
- Code: tools `TOOLS` in `space_view3d.cc`, gizmo in `view3d_gizmo.cc`, operators in
  `editors/transform/transform_ops.cc`. A new tool = one line in `TOOLS`.
- Later: Shift+X (lock a plane), typing a number, Local orientation, a tool hotkey (W).

**Adjust Last Operation** (bottom left, as in Blender). **Works.**

```
Move  ─────► [Move] moved, panel shows   ▾ Move  X 1.2  Y 0  Z 0
             change X to 2 in the panel    still one undo step "Move"
             deselect                      new step "Select", panel goes away
Ctrl+Z ────► selection back                Ctrl+Z again: back to before the move
```

- Shown for operators with `redo = true` (Move, Rotate, Scale), in the area they ran in.
  Fixed width (20 × font size); the height follows the content.
- **Orientation** (Global / View): the values are numbers along that orientation's axes, so
  switching reads the same numbers along the new axes, as in Blender. G / R / S and gizmos start in
  Global. The view is saved when the move starts, so View stays that view.
  More orientations: one line in `ORIENTATIONS` in `transform_ops.cc` (Local, Normal, Cursor, ...).
  Scale still acts on each object's own axes (no shear).
- A change there undoes the step and runs the operator again with the new values
  (`WindowManager::repeat_last`). It replaces the step; it never adds one.
- Any other undo step (select, delete, a value in Properties) or Ctrl+Z hides it.

### Outliner — `editors/space_outliner/`

- Tree: "Scene Collection", collections, objects. Sorted by name, collections first ("Box 2"
  before "Box 10"). There is no manual order, so drops never go "between" rows. **Works.**
- Click selects, Shift+click adds. Click a collection: it becomes the **active collection**
  (highlighted), new objects go there. The arrow opens and closes. **Works.**
- Double click renames in place. Enter or click away keeps, Esc cancels. Names are unique:
  a taken name gets ".001". **Works.**
- Right click opens a registered menu; every item gets the clicked row as arg `id`. **Works.**

| Right click on | Menu id | Items |
|---|---|---|
| Object | `OUTLINER_MT_object` | Copy, Paste (greyed out until written), Duplicate, Delete, Select, Deselect, Rename |
| Collection | `OUTLINER_MT_collection` | New Collection (inside it), Rename, Delete (contents move up) |
| Scene Collection, empty space | `OUTLINER_MT_context` | New Collection |

  Delete / Duplicate on a selected object act on the whole selection, on an unselected one only on it.
- Drag and drop: an object or collection onto a collection moves it in; onto an object, into that
  object's collection; onto empty space, into the Scene Collection. A selected object drags the
  whole selection. A collection cannot go into itself. **Works.**
- Eye icon at the end of each object row hides it in the viewport (closed eye = hidden).
  It runs `props.set` on `objects/<id>/visible`, so Ctrl+Z will undo it. A Boolean modifier still
  uses a hidden object, as in Blender. **Works.** Later: an eye on collections.

### Properties — `editors/space_properties/`

- Shows the **active object** (selected last).
- Tab column on the left. Tabs are registered (id, icon, "shown when", draw).

| Tab | Shows | Shown when |
|---|---|---|
| Object | name, location, rotation, scale, visible | an object is active |
| Shape | radius, size, ... | the active object is a shape |
| Light | type, color, strength | it is a light |
| Modifiers | the modifier stack | it is a shape |
| Material | color | it is a shape |

- Contents are drawn **from the property descriptions**: float → number field, vec3 → three,
  bool → checkbox, enum → row of buttons, string → text field, pointer → dropdown of objects, color → picker (later).

**Modifiers tab** (as Blender's): an **Add Modifier** button opens a small panel, one column per
category (Generate, ...), built from the modifier registry. Below, one panel per modifier:

```
▾ [x] [Boolean            ] v  X     open/close · show in viewport · name · menu · delete
      Operation  [Intersect|Union|Difference]
      Operand    [Object|Collection]
      Object     [Cube              ▾]   (only shapes that would not make a loop)
      Blend      0.200 m
```

The `v` menu (`OBJECT_MT_modifier_extra`): Duplicate, Move to First, Move to Last, Move Up, Move Down.
- Drag a number, or double click and type. Ctrl+Z works.

### Top bar — `editors/space_topbar/`

| Menu | Items |
|---|---|
| **File** | New, Open..., Save, Save As..., Export ▸, Quit |
| **Edit** | Undo, Redo, Preferences... |

Items that cannot run yet are greyed out. Workspace tabs are drawn but do nothing yet.

## Simple workspace (later, for new users)

The Layout workspace copies Blender on purpose: Blender users know it. New users get a second
workspace tab, "Simple", on the same scene.

```
┌──────────────────────────────────────┬──────────────────────┐
│                                      │ Layers               │
│          3D Viewport                 │ (o) Cylinder  Add    │
│      (the same editor)               │ (o) Cylinder  Sub ▾  │
│                                      │ (o) Torus     Add    │
│                                      ├──────────────────────┤
│                                      │ Shape: size, color,  │
│                                      │ blend, round         │
└──────────────────────────────────────┴──────────────────────┘
```

- **Viewport: the same editor.** Orbit, pan, click to select are already simple. No copy.
- **Layers: one new editor** (`space_layers/`). Outliner and Boolean in one: an ordered list,
  each row = eye, name, join mode (Add / Subtract / Intersect), drag to reorder.
  Joining is not a modifier here; see [scene.md](scene.md), "A simpler Boolean".
- **Shape: the Properties editor with fewer tabs**, or a small panel. Not a "simple modifiers"
  editor: Round and Solidify become plain sliders.
- Needs: workspace tabs that switch (`space_topbar.cc`), a manual order in groups.

## Preferences — `editors/space_preferences/`, `prefs/`

**Edit → Preferences** opens a second OS window (step 8).

- Section list on the left, values on the right, drawn from `prefs::describe()`.
- Saved in `~/.config/sdf-editor/preferences.json`, not in the scene file.
- Sections: Interface (UI scale, theme), Viewport (mesh resolution, ray march quality),
  Input (orbit style, keymap), System (GPU or CPU).

## Input

Widgets first, then the editor's keymap, then the window keymap.
Exact order: [code-structure.md](code-structure.md), "Event order".
