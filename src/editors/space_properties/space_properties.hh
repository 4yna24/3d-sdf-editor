#pragma once

#include <functional>
#include <string>

#include "wm/context.hh"

namespace editors::properties {

/** One tab in the Properties editor's tab column. Registered, like editor types.
 * The order of registration is the order in the column (Blender's order). */
struct Tab {
  std::string id;    /* "OBJECT" */
  std::string label; /* "Object": the tooltip and the title. */
  std::string icon;  /* Short text until there are icons: "OB". */
  int group = 0;     /* Tabs of one group stand together; a gap between groups. */
  /** Shown when this is true, e.g. "the active object is a light". Empty = always. */
  std::function<bool(wm::Context &)> poll;
  std::function<void(wm::Context &)> draw;
};

void register_tab(Tab tab);

/** The Properties editor, and its built-in tabs. */
void register_type();

}  // namespace editors::properties
