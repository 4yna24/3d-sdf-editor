#pragma once

/* March one ray through an SDF program on the CPU. Used for picking (click to select).
 * See ai/rendering.md, "Picking". */

#include <vector>

#include "sdf/sdf.hh"

namespace sdf {

struct RayHit {
  uint32_t object_id = 0;
  float distance = 0.0f; /* Along the ray, from its origin. */
};

/** Every object the ray hits, nearest first, each object once. Each object is marched on its
 * own, so objects behind the first one are found too (clicking again picks the next one). */
std::vector<RayHit> raycast_all(const Program &program,
                                base::vec3 origin,
                                base::vec3 direction,
                                float max_distance = 1000.0f);

}  // namespace sdf
