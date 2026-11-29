# Tech stack

Everything the project uses, in one list.

## Language and build

- **C++20** (`.cc` / `.hh`, `snake_case`, as in Blender)
- **GLSL** 3.30 core. One SDF formula file that also compiles as C++.
- **CMake** 3.24+ with **FetchContent**. One static library per module.
- **Python 3**: `tools/check_layers.py`, and glad needs `jinja2`.

## Libraries

All set up in [extern/CMakeLists.txt](../extern/CMakeLists.txt).
If a library is installed on the system, CMake uses it. Otherwise it downloads it.

| Library | Version | Used for | Only in | System package (Fedora) |
|---|---|---|---|---|
| SDL3 | 3.4.20 | Windows, input, OpenGL context | `platform` | `SDL3-devel` (**needed**, see README) |
| glad 2 | 2.0.8 | Loads OpenGL 3.3 functions | `gpu` | — (always downloaded) |
| Dear ImGui | 1.92.9b | Widgets inside areas (no docking) | `ui` | — (always downloaded) |
| GLM | 1.0.3 | Math, same names as GLSL | everywhere | `glm-devel` (optional) |
| nlohmann/json | 3.12.0 | Preferences, layout, scene files | `base` and up | `json-devel` (optional) |
| doctest | 2.5.3 | Tests | `tests/` | `doctest-devel` (optional) |
| stb_image_write | — | PNG export (later) | `io` | not added yet |

## SDF math

- Inigo Quilez's distance functions, hg_sdf
- Combine: union now; smooth union, subtract, intersect later

## Rendering (planned, step 5+)

- Ray marching in a fragment shader (default), writes depth
- Mesh mode: Surface Nets or Marching Cubes, normals from the SDF gradient
- CPU ray marcher when there is no OpenGL
- Lambert + Blinn-Phong, SDF soft shadows, SDF ambient occlusion
- One offscreen framebuffer per viewport, redraw only on change

## Design patterns (from Blender 2.8+)

- Layered modules; calling up only through registration
- Registries: editor types, shape types, operators, menus, keymaps, draw engines
- Operators (`poll`, `exec`, `invoke`, `modal`) for every change
- Property system (like RNA), values found by path
- Notifiers (what to redraw) + version numbers (what to update)
- Undo by scene copies
- `Context` passed to editors and operators
- Ids, not pointers, for long-lived links

## Files the app writes (later)

- Scene: one JSON file (`.sdfe`) with a `"version"` field
- Preferences: `~/.config/sdf-editor/preferences.json`
- Export: OBJ, STL, PNG
