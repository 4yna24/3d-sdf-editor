#include "scene/modifiers/modifiers.hh"

namespace scene {

void register_boolean(ModifierTypes &types)
{
  using props::Type;
  ModifierType &t = types.add("BOOLEAN", "Boolean", "Generate");
  t.description = "Join with other objects: intersect, union or cut away, sharp or smooth";
  t.make = [] { return BooleanModifier{}; };

  props::StructDesc &s = t.settings;
  s.add_member(&BooleanModifier::operation, "operation", "Operation", Type::Enum)
      .set_items({{"INTERSECT", "Intersect", "Keep only where both are"},
                  {"UNION", "Union", "Join both into one"},
                  {"DIFFERENCE", "Difference", "Cut the other away from this one"}});
  s.add_member(&BooleanModifier::operand_type, "operand_type", "Operand Type", Type::Enum)
      .set_items({{"OBJECT", "Object", "Use one object"},
                  {"COLLECTION", "Collection", "Use every shape in a collection"}});

  /* Only one of the two pickers is shown, depending on the operand type. */
  const auto is_object = [](const void *data) {
    return static_cast<const BooleanModifier *>(data)->operand_type == BooleanModifier::OBJECT;
  };
  s.add_member(&BooleanModifier::object, "object", "Object", Type::Pointer)
      .set_pointer_type("OBJECT")
      .set_visible(is_object)
      .set_tooltip("Used objects are not drawn on their own any more: they only shape this one");
  s.add_member(&BooleanModifier::collection, "collection", "Collection", Type::Pointer)
      .set_pointer_type("COLLECTION")
      .set_visible([is_object](const void *data) { return !is_object(data); })
      .set_tooltip("Every shape in the collection (and in the ones inside it) is used");

  s.add_member(&BooleanModifier::blend, "blend", "Blend", Type::Float)
      .range(0.0f, 100.0f)
      .set_unit(props::Unit::Length)
      .set_tooltip("How wide the smooth joint is. 0 = a sharp edge");
}

}  // namespace scene
