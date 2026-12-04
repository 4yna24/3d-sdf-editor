#include "scene/shapes/shapes.hh"

namespace scene {

/* Stands on Z. */
void register_cylinder(ShapeTypes &types)
{
  ShapeType &t = types.add("cylinder", "Cylinder", sdf::PRIM_CYLINDER);
  t.icon = "CYLINDER";
  t.menu_group = 1;
  t.params.add_float("radius", "Radius", 1.0f).range(0.001f, 1000.0f).set_unit(props::Unit::Length);
  t.params.add_float("height", "Height", 2.0f).range(0.001f, 1000.0f).set_unit(props::Unit::Length);
}

}  // namespace scene
