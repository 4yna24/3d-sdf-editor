#pragma once

/* Shared inside the space_properties folder. */

#include <string>

#include "props/props.hh"
#include "wm/context.hh"

namespace editors::properties {

/** Every property of the struct at `path`, each with the widget its description asks for.
 * Hidden ones (desc.visible) are skipped. A change runs "props.set" with the same path. */
void draw_struct(wm::Context &ctx, const std::string &path);

/** Run "props.set": change one value by its path. */
void set_value(wm::Context &ctx, const std::string &path, props::Value value);

/** The Modifiers tab (properties_modifiers.cc). */
void draw_modifiers_tab(wm::Context &ctx);
/** The Add Modifier menus and the modifier's "v" menu. */
void register_modifier_menus();

}  // namespace editors::properties
