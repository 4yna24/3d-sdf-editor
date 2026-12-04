#pragma once

/* One register function per file in this folder. Add a new shape here and in register_shapes(). */

#include "scene/shape_type.hh"

namespace scene {

void register_sphere(ShapeTypes &types);
void register_box(ShapeTypes &types);
void register_round_box(ShapeTypes &types);
void register_box_frame(ShapeTypes &types);
void register_ellipsoid(ShapeTypes &types);
void register_cylinder(ShapeTypes &types);
void register_cone(ShapeTypes &types);
void register_round_cone(ShapeTypes &types);
void register_capsule(ShapeTypes &types);
void register_torus(ShapeTypes &types);
void register_capped_torus(ShapeTypes &types);
void register_link(ShapeTypes &types);
void register_hex_prism(ShapeTypes &types);
void register_tri_prism(ShapeTypes &types);
void register_octahedron(ShapeTypes &types);
void register_pyramid(ShapeTypes &types);
void register_cut_sphere(ShapeTypes &types);
void register_hollow_sphere(ShapeTypes &types);

}  // namespace scene
