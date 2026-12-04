#include "scene/modifiers/modifiers.hh"

namespace scene {

void register_solidify(ModifierTypes &types)
{
  ModifierType &t = types.add("SOLIDIFY", "Solidify", "Generate");
  t.description = "Make the shape a hollow shell";
  t.make = [] { return SolidifyModifier{}; };
  t.settings.add_member(&SolidifyModifier::thickness, "thickness", "Thickness", props::Type::Float)
      .range(0.001f, 100.0f)
      .set_unit(props::Unit::Length)
      .set_tooltip("How thick the shell is (half inside, half outside the surface)");
}

}  // namespace scene
