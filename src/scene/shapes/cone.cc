#include "scene/shapes/shapes.hh"

namespace scene {

/* Stands on Z. Radius Top 0 = a point. */
void register_cone(ShapeTypes &types)
{
  ShapeType &t = types.add("cone", "Cone", sdf::PRIM_CONE);
  t.icon = "CONE";
  t.menu_group = 1;
  t.params.add_float("height", "Height", 2.0f).range(0.001f, 1000.0f).set_unit(props::Unit::Length);
  t.params.add_float("radius_bottom", "Radius Bottom", 1.0f).range(0.0f, 1000.0f).set_unit(props::Unit::Length);
  t.params.add_float("radius_top", "Radius Top", 0.0f).range(0.0f, 1000.0f).set_unit(props::Unit::Length);
}

}  // namespace scene
