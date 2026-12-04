#include "scene/shapes/shapes.hh"

namespace scene {

/* A bowl: a thin sphere shell, cut open at the top. */
void register_hollow_sphere(ShapeTypes &types)
{
  ShapeType &t = types.add("hollow_sphere", "Hollow Sphere", sdf::PRIM_HOLLOW_SPHERE);
  t.icon = "SPHERE";
  t.menu_group = 4;
  t.params.add_float("radius", "Radius", 1.0f).range(0.001f, 1000.0f).set_unit(props::Unit::Length);
  t.params.add_float("cut_height", "Cut Height", 0.5f).range(-1000.0f, 1000.0f).set_unit(props::Unit::Length);
  t.params.add_float("thickness", "Thickness", 0.05f).range(0.001f, 1000.0f).set_unit(props::Unit::Length);
}

}  // namespace scene
