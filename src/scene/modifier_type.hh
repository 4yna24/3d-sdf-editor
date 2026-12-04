#pragma once

/* Modifier types: one registered entry per kind of modifier, as shape types.
 * The settings are described once (props), so the Properties editor draws them and props.set
 * changes them. What a modifier does to the shape is in intern/sdf_program.cc.
 * See ai/scene.md, "Modifiers". */

#include <deque>
#include <functional>
#include <string>

#include "props/props.hh"
#include "scene/modifier.hh"

namespace scene {

struct ModifierType {
  ModifierTypeId id;       /* "BOOLEAN" */
  std::string label;       /* "Boolean": the menu item and the first name. */
  std::string description; /* Tooltip in the Add Modifier menu. */
  std::string category;    /* Column in the Add Modifier menu: "Generate", "Deform". */
  props::StructDesc settings;
  std::function<Modifier::Data()> make; /* A new one with default settings. */
};

class ModifierTypes {
 public:
  ModifierType &add(ModifierTypeId id, std::string label, std::string category);
  const ModifierType *find(const ModifierTypeId &id) const;
  const std::deque<ModifierType> &all() const
  {
    return types_;
  }

 private:
  std::deque<ModifierType> types_; /* deque: references stay valid when adding. */
};

/** The global registry, filled once at startup. */
ModifierTypes &modifier_types();

/** Register every built-in modifier. Called by app at startup. */
void register_modifiers();

/** A new modifier of a registered type, named after it. */
Modifier new_modifier(const ModifierTypeId &type);

/** The modifier's own settings (the struct inside `data`), for a props::Ref. */
void *modifier_settings(Modifier &modifier);

/** Common to every modifier: name, show_viewport, show_expanded. */
const props::StructDesc &modifier_desc();

}  // namespace scene
