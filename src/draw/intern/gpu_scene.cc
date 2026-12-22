#include "draw/gpu_scene.hh"

#include <bit>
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
  int32_t info[4];              /* type, object id, unused, unused */
  base::vec4 extra;             /* x = distance scale */
};
static_assert(sizeof(GpuPrimitive) == 144, "must match the std140 layout in the shader");

/* One step: op, index, value (the float's bits), selection. An ivec4 in the shader.
 * The last one is only for OUTPUT: 0 = not selected, 1 = selected, 2 = active. */
using GpuInstruction = int32_t[4];

/* How much of the program fits: whole objects only, so the shader never reads past the
 * buffers. Objects are in order, each ends with OUTPUT. */
static size_t fitting_code(const sdf::Program &program)
{
  size_t fits = 0;
  for (size_t i = 0; i < program.code.size() && i < size_t(MAX_CODE); i++) {
    const sdf::Instruction &in = program.code[i];
    if (in.op == sdf::OP_PRIM && in.index >= MAX_PRIMITIVES) {
      break;
    }
    if (in.op == sdf::OP_OUTPUT) {
      fits = i + 1;
    }
  }
  return fits;
}

void GpuScene::sync(const scene::Scene &scene)
{
  const sdf::Program program = scene::sdf_program(scene);
  code_count_ = int(fitting_code(program));
  if (code_count_ < int(program.code.size())) {
    base::log_warning("Too many shapes for the GPU ({} shapes, {} steps): some are not drawn",
                      program.prims.size(),
                      program.code.size());
  }

  std::vector<GpuPrimitive> prims(MAX_PRIMITIVES);
  for (int i = 0; i < int(program.prims.size()) && i < MAX_PRIMITIVES; i++) {
    const sdf::Primitive &p = program.prims[i];
    GpuPrimitive &g = prims[i];
    g.inverse_transform = p.inverse_transform;
    g.params[0] = {p.params[0], p.params[1], p.params[2], p.params[3]};
    g.params[1] = {p.params[4], p.params[5], p.params[6], p.params[7]};
    g.color = p.color;
    g.info[0] = p.type;
    g.info[1] = int32_t(p.object_id);
    g.info[2] = 0;
    g.info[3] = 0;
    g.extra = {p.distance_scale, 0.0f, 0.0f, 0.0f};
  }
  prims_.upload(prims.data(), prims.size() * sizeof(GpuPrimitive));

  std::vector<GpuInstruction> code(MAX_CODE);
  for (int i = 0; i < code_count_; i++) {
    const sdf::Instruction &in = program.code[i];
    code[i][0] = in.op;
    code[i][1] = in.index;
    code[i][2] = std::bit_cast<int32_t>(in.value); /* intBitsToFloat() in the shader */
    code[i][3] = 0;
    if (in.op == sdf::OP_OUTPUT) {
      const auto id = scene::ObjectId(in.index);
      code[i][3] = id == scene.selection.active ? 2 : scene::is_selected(scene, id) ? 1 : 0;
    }
  }
  code_.upload(code.data(), code.size() * sizeof(GpuInstruction));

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
