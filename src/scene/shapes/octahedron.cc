#include "scene/shapes/shapes.hh"

namespace scene {

/* Size = from the centre to a corner. */
void register_octahedron(ShapeTypes &types)
{
  ShapeType &t = types.add("octahedron", "Octahedron", sdf::PRIM_OCTAHEDRON);
  t.icon = "MESH";
  t.menu_group = 3;
  t.params.add_float("size", "Size", 1.0f).range(0.001f, 1000.0f).set_unit(props::Unit::Length);
}

}  // namespace scene
