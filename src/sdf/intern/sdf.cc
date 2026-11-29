#include "sdf/sdf.hh"

#include <algorithm>

namespace sdf {

/* The shared GLSL formulas, compiled as C++. */
namespace glsl {
using namespace glm;
#include "sdf/glsl/sdf_library.glsl"
}  // namespace glsl

/* The numbers in sdf.hh and in the GLSL file must be the same. */
static_assert(glsl::PRIM_SPHERE == PRIM_SPHERE && glsl::PRIM_BOX == PRIM_BOX);

static float primitive_distance(const Primitive &prim, base::vec3 p)
{
  const base::vec3 local = base::vec3(prim.inverse_transform * base::vec4(p, 1.0f));
  const float *v = prim.params;
  return glsl::sd_primitive(
      prim.type, local, {v[0], v[1], v[2], v[3]}, {v[4], v[5], v[6], v[7]});
}

float distance(const Program &program, base::vec3 p)
{
  float d = 1e10f;
  for (const Primitive &prim : program.prims) {
    /* TODO: the other combine operators. */
    d = std::min(d, primitive_distance(prim, p) * prim.distance_scale);
  }
  return d;
}

}  // namespace sdf
