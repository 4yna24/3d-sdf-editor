#pragma once

#include "base/math.hh"

namespace editors::transform {

/** transform.translate / rotate / resize (G, R, S) and their keys. */
void register_operators();

/** While a transform runs locked to an axis (X / Y / Z, or a gizmo handle): the line to draw
 * through `point` along `direction`, and which axis it is (0..2, for the color). False when no
 * transform runs or it is free. */
bool constraint_line(base::vec3 &point, base::vec3 &direction, int &axis);

}  // namespace editors::transform
