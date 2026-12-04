#include "scene/shapes/shapes.hh"

namespace scene {

/* A box with rounded edges. Radius = how round the edges are. */
void register_round_box(ShapeTypes &types)
{
  ShapeType &t = types.add("round_box", "Round Box", sdf::PRIM_ROUND_BOX);
  t.icon = "CUBE";
  t.menu_group = 0;
  t.params.add_float("size_x", "Size X", 2.0f).range(0.001f, 1000.0f).set_unit(props::Unit::Length);
  t.params.add_float("size_y", "Size Y", 2.0f).range(0.001f, 1000.0f).set_unit(props::Unit::Length);
  t.params.add_float("size_z", "Size Z", 2.0f).range(0.001f, 1000.0f).set_unit(props::Unit::Length);
  t.params.add_float("radius", "Radius", 0.2f).range(0.0f, 1000.0f).set_unit(props::Unit::Length);
}

}  // namespace scene
