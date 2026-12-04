#include "scene/modifier_type.hh"

#include "base/log.hh"
#include "scene/modifiers/modifiers.hh"

namespace scene {

ModifierType &ModifierTypes::add(ModifierTypeId id, std::string label, std::string category)
{
  ModifierType &t = types_.emplace_back();
  t.id = std::move(id);
  t.label = std::move(label);
  t.category = std::move(category);
  return t;
}

const ModifierType *ModifierTypes::find(const ModifierTypeId &id) const
{
  for (const ModifierType &t : types_) {
    if (t.id == id) {
      return &t;
    }
  }
  return nullptr;
}

ModifierTypes &modifier_types()
{
  static ModifierTypes types;
  return types;
}

void register_modifiers()
{
  ModifierTypes &types = modifier_types();
  if (!types.all().empty()) {
    return; /* Already done. */
  }
  /* The order here is the order in the Add Modifier menu. */
  register_boolean(types);
  register_round(types);
  register_solidify(types);
}

Modifier new_modifier(const ModifierTypeId &type)
{
  Modifier m;
  m.type = type;
  const ModifierType *t = modifier_types().find(type);
  if (!t) {
    base::log_warning("Unknown modifier type '{}'", type);
    m.name = type;
    return m;
  }
  m.name = t->label;
  m.data = t->make();
  return m;
}

void *modifier_settings(Modifier &modifier)
{
  return std::visit([](auto &settings) -> void * { return &settings; }, modifier.data);
}

const props::StructDesc &modifier_desc()
{
  static const props::StructDesc desc = [] {
    using props::Type;
    props::StructDesc d;
    /* The name is made unique by scene::set_property(), as Blender's name setter does. */
    d.add_member(&Modifier::name, "name", "Name", Type::String);
    d.add_member(&Modifier::show_viewport, "show_viewport", "Show in Viewport", Type::Bool);
    d.add_member(&Modifier::show_expanded, "show_expanded", "Expanded", Type::Bool);
    return d;
  }();
  return desc;
}

}  // namespace scene
