#include "scene/shapes/shapes.hh"

namespace scene {

/* Size = twice the distance from the centre to a side. */
void register_tri_prism(ShapeTypes &types)
{
  ShapeType &t = types.add("tri_prism", "Triangular Prism", sdf::PRIM_TRI_PRISM);
  t.icon = "MESH";
  t.menu_group = 3;
  t.params.add_float("size", "Size", 2.0f).range(0.001f, 1000.0f).set_unit(props::Unit::Length);
  t.params.add_float("height", "Height", 1.0f).range(0.001f, 1000.0f).set_unit(props::Unit::Length);
}

}  // namespace scene
