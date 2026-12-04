#include "scene/shapes/shapes.hh"

namespace scene {

/* Square base. */
void register_pyramid(ShapeTypes &types)
{
  ShapeType &t = types.add("pyramid", "Pyramid", sdf::PRIM_PYRAMID);
  t.icon = "CONE";
  t.menu_group = 3;
  t.params.add_float("base", "Base", 2.0f).range(0.001f, 1000.0f).set_unit(props::Unit::Length);
  t.params.add_float("height", "Height", 2.0f).range(0.001f, 1000.0f).set_unit(props::Unit::Length);
}

}  // namespace scene
