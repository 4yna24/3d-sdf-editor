#include "draw/gpu_scene.hh"

#include <cstdint>
#include <variant>
#include <vector>

#include "base/log.hh"
#include "scene/sdf_program.hh"

namespace draw {

/* One primitive as the shader sees it. The layout follows GLSL's std140 rules: every member
 * starts at a multiple of 16 bytes here, and the struct size is a multiple of 16.
 * Must match `struct Primitive` in engines/raymarch/shaders/raymarch.frag.glsl. */
struct GpuPrimitive {
  base::mat4 inverse_transform; /* world → object space */
  base::vec4 params[2];         /* params[0..3], params[4..7] */
  base::vec4 color;
  int32_t info[4];              /* type, combine, object id, unused */
  base::vec4 extra;             /* x = distance scale, y = blend */
};
static_assert(sizeof(GpuPrimitive) == 144, "must match the std140 layout in the shader");

void GpuScene::sync(const scene::Scene &scene)
{
  const sdf::Program program = scene::sdf_program(scene);
  if (int(program.prims.size()) > MAX_PRIMITIVES) {
    base::log_warning("Only the first {} of {} shapes are drawn", MAX_PRIMITIVES, program.prims.size());
  }

  std::vector<GpuPrimitive> gpu(MAX_PRIMITIVES);
  count_ = std::min(int(program.prims.size()), MAX_PRIMITIVES);
  for (int i = 0; i < count_; i++) {
    const sdf::Primitive &p = program.prims[i];
    GpuPrimitive &g = gpu[i];
    g.inverse_transform = p.inverse_transform;
    g.params[0] = {p.params[0], p.params[1], p.params[2], p.params[3]};
    g.params[1] = {p.params[4], p.params[5], p.params[6], p.params[7]};
    g.color = p.color;
    g.info[0] = p.type;
    g.info[1] = int32_t(p.combine);
    g.info[2] = int32_t(p.object_id);
    g.info[3] = 0;
    g.extra = {p.distance_scale, p.blend, 0.0f, 0.0f};
  }
  buffer_.upload(gpu.data(), gpu.size() * sizeof(GpuPrimitive));

  has_light_ = false;
  for (const auto &[id, ob] : scene.objects) {
    if (ob.visible && std::holds_alternative<scene::Light>(ob.data)) {
      has_light_ = true;
      light_position_ = ob.transform.location;
      break;
    }
  }
}

}  // namespace draw
