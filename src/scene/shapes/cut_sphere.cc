#include "scene/shapes/shapes.hh"

namespace scene {

/* A dome: a sphere with everything below Cut Height (from the centre) cut off. */
void register_cut_sphere(ShapeTypes &types)
{
  ShapeType &t = types.add("cut_sphere", "Cut Sphere", sdf::PRIM_CUT_SPHERE);
  t.icon = "SPHERE";
  t.menu_group = 4;
  t.params.add_float("radius", "Radius", 1.0f).range(0.001f, 1000.0f).set_unit(props::Unit::Length);
  t.params.add_float("cut_height", "Cut Height", -0.5f).range(-1000.0f, 1000.0f).set_unit(props::Unit::Length);
}

}  // namespace scene
