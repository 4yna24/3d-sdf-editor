#pragma once

/* Menus are lists of operator ids, registered at startup. Drawing them is written once, here. */

#include <string>
#include <vector>

#include "props/props.hh"
#include "wm/context.hh"

namespace wm {

/** One line of a menu. Usually just an operator id: {"view3d.fly"}.
 * `args` let one operator make many items (Add → Sphere, Box, ... all run "object.shape_add").
 * An operator that does not exist yet is shown greyed out, with `label` (or its id). */
struct MenuItem {
  std::string op;      /* Operator id. "-" is a separator, "menu:<id>" a submenu. */
  props::Values args;  /* Given to the operator. */
  std::string label;   /* Empty = the operator's label. */

  MenuItem(const char *op) : op(op) {}
  MenuItem(std::string op, props::Values args = {}, std::string label = {})
      : op(std::move(op)), args(std::move(args)), label(std::move(label))
  {
  }
};

struct MenuType {
  std::string id;    /* "TOPBAR_MT_file" (Blender's naming) */
  std::string label; /* "File" */
  std::vector<MenuItem> items;
};

void register_menu(MenuType menu);
const MenuType *find_menu(const std::string &id);

/** Draw the menu button and, while it is open, its items. Clicking an item runs its operator.
 * Hovering a submenu item opens the submenu next to it. */
void draw_menu(Context &ctx, const std::string &id);

/** Only the items, for a menu that is already open: a right click (context) menu.
 * `args` go to every item's operator, e.g. which object was right clicked. */
void draw_menu_items(Context &ctx, const std::string &id, const props::Values &args = {});

}  // namespace wm
