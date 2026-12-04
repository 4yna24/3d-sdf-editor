#include "scene/shapes/shapes.hh"

namespace scene {

/* A chain link. Length = its straight part. */
void register_link(ShapeTypes &types)
{
  ShapeType &t = types.add("link", "Link", sdf::PRIM_LINK);
  t.icon = "TORUS";
  t.menu_group = 2;
  t.params.add_float("length", "Length", 1.0f).range(0.0f, 1000.0f).set_unit(props::Unit::Length);
  t.params.add_float("major_radius", "Major Radius", 0.5f).range(0.001f, 1000.0f).set_unit(props::Unit::Length);
  t.params.add_float("minor_radius", "Minor Radius", 0.15f).range(0.001f, 1000.0f).set_unit(props::Unit::Length);
}

}  // namespace scene
