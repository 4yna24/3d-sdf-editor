# SDF Editor

An open source 3D editor where shapes are **signed distance fields (SDFs)**, not triangles.
The GUI and the code layout follow Blender (2.8 and newer).

## Build

Needs CMake 3.24+, a C++20 compiler, Python 3 with `jinja2` (for glad), and SDL3.

On Fedora:

```sh
sudo dnf install SDL3-devel python3-jinja2
# optional, so CMake does not download them:
sudo dnf install glm-devel json-devel doctest-devel
```

The other libraries (ImGui, glad) are always downloaded by CMake.

Needs Ninja too (`sudo dnf install ninja-build`). The settings are in `CMakePresets.json`, used by
the terminal and by VS Code's CMake extension alike:

```sh
cmake --preset dev            # configure once (Ninja, Debug, into build/)
cmake --build --preset dev    # build
./build/src/app/sdf_editor
ctest --preset dev            # module tests + layer check
```

**Error "generator : Ninja does not match the generator used previously: Unix Makefiles"?**
`build/` was configured by two tools with different settings (e.g. plain `cmake -S . -B build`
and VS Code). Delete it (`rm -rf build`) and only use the preset commands above.

**Error "SDL could not find X11 or Wayland development libraries"?**
SDL3 is not installed, so CMake downloaded it and tried to build it. Install `SDL3-devel`,
then delete the build folder (`rm -rf build`) and run `cmake --preset dev` again.

## Design

The `ai/` folder is the plan for how the app behaves and how the code is built.

| File | What it covers |
|---|---|
| [ai/guide.md](ai/guide.md) | **Start here.** What works, which 3 files to read, what to build next |
| [ai/map.md](ai/map.md) | **Where is what:** every file in one line, "I want to change X → open Y" |
| [ai/overview.md](ai/overview.md) | Goal, main rules, roadmap with status |
| [ai/code-structure.md](ai/code-structure.md) | Layers, the patterns (editor, operator, notifier), how to add new things |
| [ai/tech-stack.md](ai/tech-stack.md) | Libraries, versions, system packages, techniques |
| [ai/ui.md](ai/ui.md) | Window layout, areas, editors (viewport, outliner, properties), menus, preferences |
| [ai/scene.md](ai/scene.md) | Objects, shapes, properties, collections, undo, save/load |
| [ai/rendering.md](ai/rendering.md) | Ray marching, mesh mode, GPU / no GPU, viewport camera, lighting, picking |

Read `guide.md` first. Use `map.md` whenever you look for a file.
