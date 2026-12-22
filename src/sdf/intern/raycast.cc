#include "sdf/raycast.hh"

#include <algorithm>

namespace sdf {

/* The same march as main() in the ray march shader. */
static constexpr int MAX_STEPS = 256;

static bool march(const Program &program,
                  std::span<const Instruction> code,
                  base::vec3 origin,
                  base::vec3 dir,
                  float max_distance,
                  float &t)
{
  t = 0.0f;
  for (int i = 0; i < MAX_STEPS && t < max_distance; i++) {
    const float d = evaluate(program, code, origin + dir * t).distance;
    if (d < 0.0005f * std::max(t, 1.0f)) {
      return true;
    }
    t += d;
  }
  return false;
}

std::vector<RayHit> raycast_all(const Program &program,
                                base::vec3 origin,
                                base::vec3 direction,
                                float max_distance)
{
  const base::vec3 dir = glm::normalize(direction);
  const std::span<const Instruction> all = program.code;
  std::vector<RayHit> hits;
  size_t start = 0;
  for (size_t i = 0; i < all.size(); i++) {
    if (all[i].op != OP_OUTPUT) {
      continue;
    }
    float t = 0.0f;
    if (march(program, all.subspan(start, i + 1 - start), origin, dir, max_distance, t)) {
      hits.push_back({uint32_t(all[i].index), t});
    }
    start = i + 1;
  }
  /* Stable: objects at the same distance (B holding a copy of A, and A itself) keep one order,
   * so clicking again cycles through them the same way. */
  std::ranges::stable_sort(hits, {}, &RayHit::distance);
  return hits;
}

}  // namespace sdf
