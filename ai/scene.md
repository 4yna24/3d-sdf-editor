# Scene and editing

**Status:** objects, 18 shapes, modifiers (Boolean, Round, Solidify), paths, select, rename,
unique names, collections work. Undo comes later.
**Code:** data in `src/scene/`, properties in `src/props/`, formulas in `src/sdf/`,
object operators in `src/editors/object/`. Every file: [map.md](map.md).

## The data

From [scene/document.hh](../src/scene/document.hh), [scene/scene.hh](../src/scene/scene.hh),
[scene/object.hh](../src/scene/object.hh):

```
Document              one file
 ├─ scene
 ├─ filepath
 └─ modified

Scene
 ├─ objects      map<ObjectId, Object>
 ├─ root         Collection tree, root = "Scene Collection" (id 1)
 ├─ active_collection   new objects go here
 ├─ selection    set of ids + the active id
 ├─ world        background color, ambient
 └─ version

Object
 ├─ id           never changes, never reused
 ├─ name, visible
 ├─ transform    location, rotation (Euler XYZ, radians), scale: 3 numbers each
 ├─ version      goes up on every change
 └─ data         SdfShape | Light | Camera
```

- **Rotation is Euler, not a quaternion**, so what the user typed stays (190° stays 190°).
- **Scale has 3 numbers.** Uneven scale makes the SDF distance inexact. `sdf_program()` multiplies by
  the smallest scale: the distance is then never too big, so ray marching stays safe.
- **Collections only organise.** They do not change shapes. Each has an id (never reused);
  each object is in exactly one collection. Removing a collection moves its contents to its parent.
- **Names are unique**, objects among objects, collections among collections, as in Blender:
  "Box", "Box.001", ... (`unique_object_name()`). So a name can show the user which object is meant
  (e.g. the other object of a modifier). Code still links by id; the name is only shown.
- **Lights and cameras are objects** with no SDF. The viewport draws them as icons.
- Everything is plain copyable data. That keeps undo and background jobs simple.

## Shapes

```cpp
struct SdfShape {
  ShapeTypeId type;              // "sphere", "box", "torus", ...
  std::array<float, 8> params;   // what they mean is given by the shape type
  Material material;
  sdf::Combine combine;          // Union now. Later SmoothUnion, Subtract, Intersect
};
```

A shape type is split in two places:

| What | Where |
|---|---|
| The formula (math, Inigo Quilez's) | [sdf/glsl/sdf_library.glsl](../src/sdf/glsl/sdf_library.glsl) |
| The description (label, icon, which number is which) | [scene/shapes/sphere.cc](../src/scene/shapes/sphere.cc), [box.cc](../src/scene/shapes/box.cc) |

- Every shape is centred on its origin and stands on Z. IQ's formulas have Y up; `sd_primitive()`
  swaps Y and Z for those.
- Sizes in params are what the user sees (full height, full size); formulas often want half.
- `menu_group` puts separators in the Add ▸ SDF menu.

```cpp
// scene/shapes/sphere.cc
ShapeType &t = types.add("sphere", "Sphere", sdf::PRIM_SPHERE);
t.params.add_float("radius", "Radius", 1.0f).range(0.001f, 1000.0f).set_unit(props::Unit::Length);
```

## Modifiers — [scene/modifier.hh](../src/scene/modifier.hh)

As in Blender: each object has a stack of modifiers, run top to bottom. Only SDF shapes use them.

```
Object.modifiers[]
 └─ Modifier: type ("BOOLEAN"), name (unique in the object), show_viewport, show_expanded,
              data = BooleanModifier | SolidifyModifier | RoundModifier
```

| Type | Settings | What it does |
|---|---|---|
| Boolean | Operation (Intersect, Union, Difference), Operand Type (Object, Collection), Object / Collection, Blend | Joins this shape with others. Blend > 0 = a smooth joint (IQ's smooth min/max). |
| Round | Radius | Grows the shape; edges become round. |
| Solidify | Thickness | A hollow shell. |

- **Operands are drawn only through the Boolean** that uses them (`operand_objects()`). Blender
  users hide the cutter by hand; with SDFs a visible cutter would fill the hole, so it is automatic.
  Switch the modifier off (show_viewport) and the operand is drawn again.
- An operand can have its own modifiers (a cutter with a cutter). **Loops are refused**:
  `set_property()` undoes a pointer that would make an object use itself (`uses_object()`),
  and the Object list in the UI leaves those objects out.
- A collection operand: every shape in it and in its children, joined first, as in Blender.
- Deleting an object or collection clears the Booleans that pointed at it.
- Links are ids; the UI shows the current name. Modifier operators find a modifier by name.
- New type: a struct in `modifier.hh` (add it to `Modifier::Data`), a file in `scene/modifiers/`,
  its step(s) in `intern/sdf_program.cc`.

Paths: `objects/<id>/modifiers/<i>` (name, show_viewport, show_expanded),
`objects/<id>/modifiers/<i>/settings` (the type's settings).

## Property descriptions — [props/props.hh](../src/props/props.hh)

Every type lists its properties **once**: id, label, type, default, range, unit, tooltip.

Used by: the Properties editor, the Preferences editor, save/load, operator inputs, `props.set`.

A value is found by a **path**, e.g. `objects/2/transform/location`. A small version of Blender's RNA.
Code: [scene/scene_props.hh](../src/scene/scene_props.hh). Paths so far: `objects/<id>/transform`, `objects/<id>/shape`,
`objects/<id>/modifiers/<i>`, `objects/<id>/modifiers/<i>/settings`.

Types: float, vec3, bool, int, string, **enum** (an int + `items`, drawn as a row of buttons) and
**pointer** (an int id + `pointer_type` "OBJECT" / "COLLECTION"; the Properties editor gives the list
to choose from). `visible` hides a property depending on others (Object vs Collection).

**Ref** = two pointers: `desc` (which properties exist) + `data` (where their values are).
It is not for the GPU; it lets one drawing function show any data. Blender calls it PointerRNA.

| Path | desc | data | get/set made by |
|---|---|---|---|
| `.../transform` | `transform_desc()`, the same for all objects | `&object.transform` | `add_member()`: named fields |
| `.../shape` | the shape type's `params` (sphere: Radius; box: Size X/Y/Z) | `shape.params.data()` | `link_params()`: slot i of the array |

```
Properties tab → scene::resolve(path) → desc.get() → ui::property() draws it
user drags     → run_operator("props.set", path, value)
               → scene::set_property(): clamp, write, object.version++ → notifier → redraw
```

## Changing data

- All changes go through **operators**.
- Operators change data only with `scene` functions (`add_object`, `remove_object`, ...).
  These keep ids, collections and versions right.
- Editors and draw engines only **read** the scene.

## Change tracking

- Each object and the scene have a `version` that goes up on change.
- The draw code compares with the last version it saw:
  transform changed → new matrix; shape changed → new GPU entry / new mesh; nothing → nothing.
- Operators also send a **notifier**, so the right areas redraw.

## Undo (step 3) — [wm/undo.hh](../src/wm/undo.hh)

- A copy of the scene after each operator with `undo = true`.
- Dragging a number changes it live, but makes **one** undo step on mouse release.
- Selection changes are not undo steps at first.

## Save / load (step 9) — [io/io.hh](../src/io/io.hh)

- One JSON file (`scene.sdfe`) with `"version": 1`.
- `io` writes the scene from the property descriptions, so a new shape needs no save code.
- `wm` adds the layout and each editor's `save_state()`.
- Old files are upgraded on load.

## Export (step 9)

- **Image:** render the viewport to PNG.
- **Mesh:** the mesher, on a finer grid. OBJ or STL.
