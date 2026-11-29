# User interface

The layout follows Blender 2.8+. The names are Blender's too, so Blender's manual helps.

**Status:** areas, edges, type button, top bar menus work. The editors are empty boxes.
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
| **Region** | Part of an area: header and main. Later toolbar (T) and sidebar (N). |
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

- Header: `View`, `Add` menus. Mode switch `Ray march | Mesh` on the right (one per viewport). **Works, menus empty.**
- Shift+A: the Add menu at the mouse.
- Left click selects, Shift+click adds, empty space clears.
- Middle mouse orbits, Shift+middle pans, wheel zooms, numpad views, numpad `.` frames.
- Draws grid, axes, light icons, selection outline.
- Later: G/R/S and gizmos, as one modal operator = one undo step.

### Outliner — `editors/space_outliner/`

- Tree: "Scene Collection", collections, objects.
- Click selects. Double click renames. Eye icon hides.
- Right click: Delete, Duplicate, New Collection.

### Properties — `editors/space_properties/`

- Shows the **active object** (selected last).
- Tab column on the left. Tabs are registered (id, icon, "shown when", draw).

| Tab | Shows | Shown when |
|---|---|---|
| Object | name, location, rotation, scale, visible | an object is active |
| Shape | radius, size, ... | the active object is a shape |
| Light | type, color, strength | it is a light |
| Material | color | it is a shape |

- Contents are drawn **from the property descriptions**: float → number field, vec3 → three, color → picker.
- Drag a number, or double click and type. Ctrl+Z works.

### Top bar — `editors/space_topbar/`

| Menu | Items |
|---|---|
| **File** | New, Open..., Save, Save As..., Export ▸, Quit |
| **Edit** | Undo, Redo, Preferences... |

Items that cannot run yet are greyed out. Workspace tabs are drawn but do nothing yet.

## Preferences — `editors/space_preferences/`, `prefs/`

**Edit → Preferences** opens a second OS window (step 8).

- Section list on the left, values on the right, drawn from `prefs::describe()`.
- Saved in `~/.config/sdf-editor/preferences.json`, not in the scene file.
- Sections: Interface (UI scale, theme), Viewport (mesh resolution, ray march quality),
  Input (orbit style, keymap), System (GPU or CPU).

## Input

Widgets first, then the editor's keymap, then the window keymap.
Exact order: [code-structure.md](code-structure.md), "Event order".
