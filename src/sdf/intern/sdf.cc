#include "sdf/sdf.hh"

#include <algorithm>
#include <cmath>

namespace sdf {

/* The shared GLSL formulas, compiled as C++. */
namespace glsl {
using namespace glm;
#include "sdf/glsl/sdf_library.glsl"
}  // namespace glsl

/* The numbers in sdf.hh and in the GLSL file must be the same. */
static_assert(glsl::PRIM_SPHERE == PRIM_SPHERE && glsl::PRIM_BOX == PRIM_BOX &&
              glsl::PRIM_ROUND_BOX == PRIM_ROUND_BOX && glsl::PRIM_BOX_FRAME == PRIM_BOX_FRAME &&
              glsl::PRIM_TORUS == PRIM_TORUS && glsl::PRIM_CAPPED_TORUS == PRIM_CAPPED_TORUS &&
              glsl::PRIM_LINK == PRIM_LINK && glsl::PRIM_CYLINDER == PRIM_CYLINDER &&
              glsl::PRIM_CONE == PRIM_CONE && glsl::PRIM_ROUND_CONE == PRIM_ROUND_CONE &&
              glsl::PRIM_CAPSULE == PRIM_CAPSULE && glsl::PRIM_HEX_PRISM == PRIM_HEX_PRISM &&
              glsl::PRIM_TRI_PRISM == PRIM_TRI_PRISM && glsl::PRIM_OCTAHEDRON == PRIM_OCTAHEDRON &&
              glsl::PRIM_PYRAMID == PRIM_PYRAMID && glsl::PRIM_ELLIPSOID == PRIM_ELLIPSOID &&
              glsl::PRIM_CUT_SPHERE == PRIM_CUT_SPHERE &&
              glsl::PRIM_HOLLOW_SPHERE == PRIM_HOLLOW_SPHERE);
static_assert(glsl::OP_PRIM == OP_PRIM && glsl::OP_UNION == OP_UNION &&
              glsl::OP_SUBTRACT == OP_SUBTRACT && glsl::OP_INTERSECT == OP_INTERSECT &&
              glsl::OP_ROUND == OP_ROUND && glsl::OP_SHELL == OP_SHELL &&
              glsl::OP_OUTPUT == OP_OUTPUT);

static float primitive_distance(const Primitive &prim, base::vec3 p)
{
  const base::vec3 local = base::vec3(prim.inverse_transform * base::vec4(p, 1.0f));
  const float *v = prim.params;
  return glsl::sd_primitive(
      prim.type, local, {v[0], v[1], v[2], v[3]}, {v[4], v[5], v[6], v[7]});
}

Hit evaluate(const Program &program, base::vec3 p)
{
  return evaluate(program, program.code, p);
}

/* The same steps as map() in the ray march shader. Keep the two alike. */
Hit evaluate(const Program &program, std::span<const Instruction> code, base::vec3 p)
{
  struct Entry {
    float d;
    base::vec3 color;
  };
  Entry stack[MAX_STACK];
  int top = 0;
  Hit hit;
  for (const Instruction &in : code) {
    switch (in.op) {
      case OP_PRIM: {
        if (top == MAX_STACK || in.index < 0 || in.index >= int(program.prims.size())) {
          return hit; /* A broken program; scene::sdf_program() never makes one. */
        }
        const Primitive &prim = program.prims[in.index];
        stack[top++] = {primitive_distance(prim, p) * prim.distance_scale, base::vec3(prim.color)};
        break;
      }
      case OP_ROUND:
        stack[top - 1].d -= in.value;
        break;
      case OP_SHELL:
        stack[top - 1].d = std::abs(stack[top - 1].d) - in.value;
        break;
      case OP_OUTPUT:
        top--;
        if (stack[top].d < hit.distance) {
          hit = {stack[top].d, stack[top].color, uint32_t(in.index)};
        }
        break;
      default: { /* UNION, SUBTRACT, INTERSECT */
        top--;
        Entry &a = stack[top - 1];
        const Entry &b = stack[top];
        const base::vec2 r = glsl::combine(in.op, a.d, b.d, in.value);
        a = {r.x, glm::mix(a.color, b.color, r.y)};
        break;
      }
    }
  }
  return hit;
}

float distance(const Program &program, base::vec3 p)
{
  return evaluate(program, p).distance;
}

}  // namespace sdf
