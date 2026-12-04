#include "scene/shapes/shapes.hh"

namespace scene {

/* A ring lying in the XY plane. */
void register_torus(ShapeTypes &types)
{
  ShapeType &t = types.add("torus", "Torus", sdf::PRIM_TORUS);
  t.icon = "TORUS";
  t.menu_group = 2;
  t.params.add_float("major_radius", "Major Radius", 1.0f).range(0.001f, 1000.0f).set_unit(props::Unit::Length);
  t.params.add_float("minor_radius", "Minor Radius", 0.25f).range(0.001f, 1000.0f).set_unit(props::Unit::Length);
}

}  // namespace scene
