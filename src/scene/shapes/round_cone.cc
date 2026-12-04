#include "scene/shapes/shapes.hh"

namespace scene {

/* Two spheres joined smoothly. Height = between their centres. */
void register_round_cone(ShapeTypes &types)
{
  ShapeType &t = types.add("round_cone", "Round Cone", sdf::PRIM_ROUND_CONE);
  t.icon = "CONE";
  t.menu_group = 1;
  t.params.add_float("radius_bottom", "Radius Bottom", 1.0f).range(0.001f, 1000.0f).set_unit(props::Unit::Length);
  t.params.add_float("radius_top", "Radius Top", 0.5f).range(0.001f, 1000.0f).set_unit(props::Unit::Length);
  t.params.add_float("height", "Height", 2.0f).range(0.001f, 1000.0f).set_unit(props::Unit::Length);
}

}  // namespace scene
