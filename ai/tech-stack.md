# Tech stack

Everything the project uses, in one list. Details are in the other files in `ai/`.

## Language and build

- **C++20** (`.cc` / `.hh`, `snake_case`, as in Blender)
- **GLSL** (OpenGL 3.3 core), one shared SDF library that also compiles as C++
- **CMake** + **FetchContent**: one library per module, fetches outside libraries
- **Python**: `tools/check_layers.py` checks module includes

## Libraries

| Library | Used for | Only in |
|---|---|---|
| SDL3 | OS windows, input, file dialogs, clipboard, time | `platform` |
| OpenGL 3.3 core + glad | Graphics | `gpu` |
| Dear ImGui | Widgets inside areas (no docking) | `ui` |
| GLM | Math, same names as GLSL | everywhere |
| nlohmann/json | Scene files, preferences, layout | `base`, `io`, `prefs` |
| stb_image_write | PNG export (later) | `io` |
| doctest | Tests | `tests/` folders |

## SDF math

- Inigo Quilez's distance functions
- hg_sdf
- Combine: union; later smooth union, subtract, intersect

## Rendering

- Ray marching in a fragment shader (default mode), writes depth
- Mesh mode: **Surface Nets** or **Marching Cubes**, normals from the SDF gradient
- CPU ray marcher as fallback when there is no OpenGL (also Mesa llvmpipe as software OpenGL)
- Lambert diffuse + Blinn-Phong highlights, SDF soft shadows, SDF ambient occlusion (later)
- Offscreen framebuffer per viewport, redraw only on change
- Bounding spheres per object; BVH later

## Design patterns (from Blender 2.8+)

- Layered modules, calling up only through registration
- Registries: editor types, shape types, operators, menus, keymaps, Properties tabs, draw engines
- Operators (`poll`, `exec`, `invoke`, `modal`) for every change
- Property system (like Blender's RNA), values found by path
- Notifiers (what to redraw) + version numbers (what to update)
- Undo by full scene copies
- `Context` passed to editors and operators
- Ids, not pointers, for long-lived links
- Thread pool for background jobs (mesher, CPU render, export), jobs work on copies

## Files

- Scene: one JSON file (`.sdfe`) with a `"version"` field
- Preferences: `~/.config/sdf-editor/preferences.json`
- Export: OBJ, STL, PNG (later)

## Later

- Vulkan (inside `gpu` only), shadow maps, path tracer engine, scripting
