#include "scene/shapes/shapes.hh"

namespace scene {

/* Radius = from the centre to the middle of a side. */
void register_hex_prism(ShapeTypes &types)
{
  ShapeType &t = types.add("hex_prism", "Hexagonal Prism", sdf::PRIM_HEX_PRISM);
  t.icon = "MESH";
  t.menu_group = 3;
  t.params.add_float("radius", "Radius", 1.0f).range(0.001f, 1000.0f).set_unit(props::Unit::Length);
  t.params.add_float("height", "Height", 1.0f).range(0.001f, 1000.0f).set_unit(props::Unit::Length);
}

}  // namespace scene
