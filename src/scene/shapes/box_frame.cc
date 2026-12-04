#include "scene/shapes/shapes.hh"

namespace scene {

/* Only the 12 edges of a box. */
void register_box_frame(ShapeTypes &types)
{
  ShapeType &t = types.add("box_frame", "Box Frame", sdf::PRIM_BOX_FRAME);
  t.icon = "CUBE";
  t.menu_group = 0;
  t.params.add_float("size_x", "Size X", 2.0f).range(0.001f, 1000.0f).set_unit(props::Unit::Length);
  t.params.add_float("size_y", "Size Y", 2.0f).range(0.001f, 1000.0f).set_unit(props::Unit::Length);
  t.params.add_float("size_z", "Size Z", 2.0f).range(0.001f, 1000.0f).set_unit(props::Unit::Length);
  t.params.add_float("thickness", "Thickness", 0.1f).range(0.001f, 1000.0f).set_unit(props::Unit::Length);
}

}  // namespace scene
