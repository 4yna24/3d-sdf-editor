#pragma once

/* The scene on the GPU: the SDF program in two uniform buffers (its shapes, its steps), plus the
 * light. The ray march shader reads them as `uniform Primitives` and `uniform Code` (same layout,
 * see gpu_scene.cc).
 *
 * TODO(later): shared by all viewports; upload only objects whose version changed;
 *              more than MAX_PRIMITIVES (a texture buffer instead of a uniform buffer). */

#include "gpu/buffer.hh"
#include "scene/scene.hh"

namespace draw {

/** OpenGL 3.3 promises 16 KB per uniform buffer: 96 primitives of 144 bytes fit. */
inline constexpr int MAX_PRIMITIVES = 96;
/** Steps of the program (16 bytes each). */
inline constexpr int MAX_CODE = 512;

class GpuScene {
 public:
  /** Upload the visible SDF objects and the light. Cheap: at most a few KB. */
  void sync(const scene::Scene &scene);
  void bind(int primitives_binding, int code_binding) const
  {
    prims_.bind(primitives_binding);
    code_.bind(code_binding);
  }

  int code_count() const
  {
    return code_count_;
  }
  /** The first Light object, used as a point light. None → the shader uses a headlight. */
  bool has_light() const
  {
    return has_light_;
  }
  base::vec3 light_position() const
  {
    return light_position_;
  }

 private:
  gpu::UniformBuffer prims_;
  gpu::UniformBuffer code_;
  int code_count_ = 0;
  bool has_light_ = false;
  base::vec3 light_position_{0.0f};
};

}  // namespace draw
