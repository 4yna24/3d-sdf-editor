#include "scene/shapes/shapes.hh"

namespace scene {

/* A line made thick. Height = the straight part. */
void register_capsule(ShapeTypes &types)
{
  ShapeType &t = types.add("capsule", "Capsule", sdf::PRIM_CAPSULE);
  t.icon = "CAPSULE";
  t.menu_group = 1;
  t.params.add_float("height", "Height", 2.0f).range(0.0f, 1000.0f).set_unit(props::Unit::Length);
  t.params.add_float("radius", "Radius", 0.5f).range(0.001f, 1000.0f).set_unit(props::Unit::Length);
}

}  // namespace scene
