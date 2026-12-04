#include "scene/shapes/shapes.hh"

namespace scene {

/* A stretched sphere: one radius per axis. */
void register_ellipsoid(ShapeTypes &types)
{
  ShapeType &t = types.add("ellipsoid", "Ellipsoid", sdf::PRIM_ELLIPSOID);
  t.icon = "SPHERE";
  t.menu_group = 0;
  t.params.add_float("radius_x", "Radius X", 1.5f).range(0.001f, 1000.0f).set_unit(props::Unit::Length);
  t.params.add_float("radius_y", "Radius Y", 1.0f).range(0.001f, 1000.0f).set_unit(props::Unit::Length);
  t.params.add_float("radius_z", "Radius Z", 0.75f).range(0.001f, 1000.0f).set_unit(props::Unit::Length);
}

}  // namespace scene
