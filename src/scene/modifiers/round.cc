#include "scene/modifiers/modifiers.hh"

namespace scene {

void register_round(ModifierTypes &types)
{
  ModifierType &t = types.add("ROUND", "Round", "Generate");
  t.description = "Grow the shape, making every edge round";
  t.make = [] { return RoundModifier{}; };
  t.settings.add_member(&RoundModifier::radius, "radius", "Radius", props::Type::Float)
      .range(0.0f, 100.0f)
      .set_unit(props::Unit::Length)
      .set_tooltip("How much the shape grows, and how round its edges become");
}

}  // namespace scene
