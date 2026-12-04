#pragma once

/* One register function per file in this folder. Add a new modifier here and in
 * register_modifiers(); what it does goes in intern/sdf_program.cc. */

#include "scene/modifier_type.hh"

namespace scene {

void register_boolean(ModifierTypes &types);
void register_solidify(ModifierTypes &types);
void register_round(ModifierTypes &types);

}  // namespace scene
