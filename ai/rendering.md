# Rendering

**Status:** ray march mode works: shapes, one point light (or a headlight), ground grid, fly camera,
orbit / pan / zoom / frame, click to select, an orange tint on selected objects.
It renders into one image per viewport, only when something changed. Not yet: shadows,
selection outline, depth for overlays, mesh mode.
**Code:** math and mesher in `src/sdf/`, drawing in `src/draw/`, OpenGL in `src/gpu/`,
camera in `src/editors/space_view3d/`. Every file: [map.md](map.md).

## Two viewport modes

| Mode | How | Good for |
|---|---|---|
| **Ray march** (default) | A fragment shader steps along each pixel's ray through the SDF. | The exact shape. |
| **Mesh** | The SDF is turned into triangles once, then drawn normally. | Weak GPUs; previewing export. |

```
Scene
  │  scene::sdf_program()               scene/intern/sdf_program.cc
  ▼
SDF program: flat list of primitives    sdf/sdf.hh
  ├─ upload to GPU buffer               draw/gpu_scene.hh   → ray march shader
  └─ mesher jobs                        sdf/mesher.hh       → mesh shader
  ▼
one image per viewport                  gpu/framebuffer.hh
  ▼
shown in the area                       ui::image() (to add)
```

Each mode is a **draw engine** ([draw/engine.hh](../src/draw/engine.hh)):
`sync(scene)` picks up changes, `draw(view, target)` draws the image. A new mode = a new engine.

## One SDF library for GPU and CPU

All formulas live in **one file**, [sdf/glsl/sdf_library.glsl](../src/sdf/glsl/sdf_library.glsl).
It also compiles as C++ with GLM (same names: `vec3`, `length`, `max`). See `sdf/intern/sdf.cc`.

- The GPU shaders include it.
- The CPU uses it for picking, the mesher and the CPU fallback.
- So GPU and CPU always see the same shape.

Step 5: move the type `switch` from `sdf/intern/sdf.cc` into the GLSL file (`sd_primitive()`).

## The SDF program

`scene::sdf_program(scene)` turns the objects and their modifiers into a **program for a small
stack calculator** ([sdf/sdf.hh](../src/sdf/sdf.hh)):

- `prims`: the shapes (type, params[8], inverse transform, color, object id).
- `code`: the steps. `PRIM i` pushes a distance; `UNION / SUBTRACT / INTERSECT blend` pop two,
  push one; `ROUND r`, `SHELL t` change the top; `OUTPUT id` pops one finished object.

```
Sphere with Boolean Difference (Box, blend 0.2), then Round 0.1:
  PRIM 0 (sphere)   PRIM 1 (box)   SUBTRACT 0.2   ROUND 0.1   OUTPUT sphere
```

- The nearest OUTPUT wins; its colour and object id are the hit (picking later reads the id).
- Smooth joints mix the two colours. A cut face takes the cutter's colour.
- The stack holds `sdf::MAX_STACK` (8) entries: each nested Boolean needs one more. Deeper
  objects are not drawn, with a warning.
- The CPU (`sdf::evaluate`) and the shader (`map()`) run the same steps. **Keep the two alike.**
- On the GPU: shapes in one uniform buffer (max 96), steps in another (max 512, `ivec4`, the float
  as bits). Only whole objects are uploaded when they do not all fit.
- Later: deform modifiers (Mirror, Array, Twist, Bend) change the *point* before the shapes are
  measured; they need a second stack of points. Rebuild only objects whose version changed.

## Ray march mode

1. Upload the program to a GPU buffer. One object changed → upload only its entry.
2. The shader's `map(p)` runs the program steps: for each shape move `p` into object space, run the formula; combine on the stack.
3. Changing a number only updates the buffer. No shader recompile.
4. Bounding spheres skip far objects. Later a BVH.
5. The shader writes **depth**, so the grid and icons hide correctly behind shapes.

## Mesh mode (step 7)

- Sample the SDF on a grid → triangles. **Surface Nets** or **Marching Cubes**.
- Mesh each object in its own space. Moving it = new matrix, not a new mesh.
- Runs in background jobs. The old mesh is shown until the new one is ready.
- Normals from the SDF gradient, so lighting is smooth.

## Draw only on change

- Each viewport draws into its own offscreen image.
- Nothing changed → show the old image.
- While the camera moves: lower resolution, fewer steps, no shadows.

## GPU or no GPU

| Situation | What happens |
|---|---|
| OpenGL 3.3+ GPU | Normal. |
| Software OpenGL (Mesa llvmpipe) | Works slowly. Lower resolution; Mesh mode suggested. |
| No OpenGL | A multithreaded CPU ray marcher draws an image. |

Preferences → System can force a choice.

## Viewport camera

Not a scene object. Each 3D Viewport has its own, saved with the layout.

```
ViewportCamera:  position, yaw, pitch, fov, distance   (editors/space_view3d/camera.hh)
pivot = position + forward × distance                   orbit and zoom work around it
```

**View → Fly Navigation** (`view3d.fly`): mouse looks, WASD moves, Q/E down/up, wheel = speed,
Esc / Enter / click stops and the camera stays. The pivot moves along.

Mouse, as in Blender ([view3d_navigate.cc](../src/editors/space_view3d/view3d_navigate.cc)):

| Input | Action | Status |
|---|---|---|
| Middle drag | `view3d.orbit`: turn around the pivot | works |
| Shift + middle drag | `view3d.pan`: up/down/left/right, never forward. The pivot stays under the mouse | works |
| Wheel | `view3d.zoom`: toward / away from the pivot, never past it | works |
| Numpad . (and .) | `view3d.view_selected`: frame the selection, it becomes the pivot | works (size is rough) |
| Ctrl + middle drag | Zoom | later |
| Numpad 1 / 3 / 7 (Ctrl: opposite) | Front / right / top | later |
| Numpad 5 | Perspective / ortho | later |

- Orbit and pan capture the mouse, so a drag never stops at the screen edge.
- Blender's main `.` opens a pivot menu. We have none, so it frames too.
- Framing guesses the size from the shape numbers. Exact bounds from the SDF come later.

The camera makes the `View` ([draw/view.hh](../src/draw/view.hh)): view and projection matrices.

## Lighting

Lights are objects: **Sun** (direction) and **Point** (position), with color and strength.

| Shading | Light used |
|---|---|
| **Solid** (default) | A fixed studio light that follows the view. Scene lights ignored. |
| **Lit** | Scene lights + world ambient. No lights → one default sun. |

Lambert + Blinn-Phong. Soft shadows by marching toward each light (ray march only).
Ambient occlusion later.

## Picking — [view3d_select.cc](../src/editors/space_view3d/view3d_select.cc)

1. Mouse position → ray (from the viewport camera).
2. `sdf::raycast_all()` marches it **on the CPU** ([sdf/raycast.hh](../src/sdf/raycast.hh)), once
   per object (per OUTPUT) → every object on the ray, nearest first.
3. The front one is selected. When the active object is under the mouse, the one behind it is
   picked instead, then the next, then the front one again (Blender's click cycling).
   Nothing hit → selection cleared. Hidden objects are not in the program, so they are skipped.
4. Later: lights and cameras, by distance to their icon on screen.

Works the same in both modes and without a GPU.

## Showing the selection

- Ray march now: each OUTPUT step carries 0 / 1 / 2 (not / selected / active) in its unused 4th
  slot ([gpu_scene.cc](../src/draw/intern/gpu_scene.cc)). The shader tints that object orange.
- Later: an outline instead (Blender's look). Mesh: the selected mesh drawn again as an outline.
