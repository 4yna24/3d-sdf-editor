# Rendering

**Status:** ray march mode works: shapes, one point light (or a headlight), ground grid, fly camera.
It renders into one image per viewport, only when something changed. Not yet: orbit camera, shadows,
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

`scene::sdf_program(scene)` makes one `sdf::Primitive` per visible shape:
type, combine, blend, params[8], inverse transform, color, object id.

It is a plain struct, so it can be uploaded to the GPU as is.
Later: rebuild only objects whose version changed.

## Ray march mode

1. Upload the program to a GPU buffer. One object changed → upload only its entry.
2. The shader's `map(p)` loops over the entries: move `p` into object space, run the formula, combine.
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
ViewportCamera:  position, yaw, pitch, fov        (editors/space_view3d/camera.hh)
```

Now: **View → Fly Navigation** (`view3d.fly`): mouse looks, WASD moves, Q/E down/up, wheel = speed,
Esc / Enter / click stops and the camera stays. Planned (orbit, Blender's default):

| Input | Action (`view3d.*` operators) |
|---|---|
| Middle mouse | Orbit |
| Shift + middle | Pan |
| Wheel / Ctrl + middle | Zoom |
| Numpad 1 / 3 / 7 (Ctrl: opposite) | Front / right / top |
| Numpad 5 | Perspective / ortho |
| Numpad . | Frame selected |

The camera makes the `View` ([draw/view.hh](../src/draw/view.hh)): view and projection matrices.

## Lighting

Lights are objects: **Sun** (direction) and **Point** (position), with color and strength.

| Shading | Light used |
|---|---|
| **Solid** (default) | A fixed studio light that follows the view. Scene lights ignored. |
| **Lit** | Scene lights + world ambient. No lights → one default sun. |

Lambert + Blinn-Phong. Soft shadows by marching toward each light (ray march only).
Ambient occlusion later.

## Picking (step 6)

1. Mouse position → ray (from the viewport camera).
2. `sdf::raycast()` marches it **on the CPU** ([sdf/raycast.hh](../src/sdf/raycast.hh)) → object id.
3. That object is selected. Nothing hit → selection cleared.
4. Lights and cameras: by distance to their icon on screen.

Works the same in both modes and without a GPU.

## Showing the selection

- Ray march: the shader gets the selected ids and draws an outline or tint.
- Mesh: the selected mesh is drawn again as an outline.
