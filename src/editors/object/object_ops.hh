#pragma once

namespace editors::object {

/** Object operators: add, delete, duplicate, rename, select. */
void register_operators();

/** Modifier operators (object_modifier.cc): add, remove, copy, move. Called by
 * register_operators(). */
void register_modifier_operators();

}  // namespace editors::object
