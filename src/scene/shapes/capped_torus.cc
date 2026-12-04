#include "scene/shapes/shapes.hh"

namespace scene {

/* A torus cut open. Angle = half of the part that is kept (180° = whole). */
void register_capped_torus(ShapeTypes &types)
{
  ShapeType &t = types.add("capped_torus", "Capped Torus", sdf::PRIM_CAPPED_TORUS);
  t.icon = "TORUS";
  t.menu_group = 2;
  t.params.add_float("major_radius", "Major Radius", 1.0f).range(0.001f, 1000.0f).set_unit(props::Unit::Length);
  t.params.add_float("minor_radius", "Minor Radius", 0.25f).range(0.001f, 1000.0f).set_unit(props::Unit::Length);
  t.params.add_float("angle", "Angle", 2.0f).range(0.0f, 3.14159265f).set_unit(props::Unit::Angle);
}

}  // namespace scene
