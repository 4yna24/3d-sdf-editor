#include "wm/menu.hh"

#include <map>

#include "ui/widgets.hh"
#include "wm/keymap.hh"
#include "wm/operator.hh"
#include "wm/window_manager.hh"

namespace wm {

static std::map<std::string, MenuType> &registry()
{
  static std::map<std::string, MenuType> menus;
  return menus;
}

void register_menu(MenuType menu)
{
  std::string id = menu.id;
  registry()[id] = std::move(menu);
}

const MenuType *find_menu(const std::string &id)
{
  auto it = registry().find(id);
  return it == registry().end() ? nullptr : &it->second;
}

static void draw_item(Context &ctx, const MenuItem &item, const props::Values &extra)
{
  if (item.op == "-") {
    ui::menu_separator();
    return;
  }
  if (item.op.starts_with("menu:")) {
    draw_menu(ctx, item.op.substr(5));
    return;
  }
  const OperatorType *ot = find_operator(item.op);
  if (!ot) {
    /* Not written yet: greyed out. */
    ui::menu_item(item.label.empty() ? item.op : item.label, {}, false);
    return;
  }
  const bool enabled = !ot->poll || ot->poll(ctx);
  const std::string &label = item.label.empty() ? ot->label : item.label;
  if (ui::menu_item(label, shortcut_text(ot->id), enabled)) {
    props::Values args = item.args;
    args.merge(extra);
    ctx.wm.run_operator(ot->id, std::move(args));
  }
  if (!ot->description.empty()) {
    ui::tooltip(ot->description);
  }
}

void draw_menu_items(Context &ctx, const std::string &id, const props::Values &args)
{
  const MenuType *menu = find_menu(id);
  if (!menu) {
    return;
  }
  for (const MenuItem &item : menu->items) {
    draw_item(ctx, item, args);
  }
}

void draw_menu(Context &ctx, const std::string &id)
{
  const MenuType *menu = find_menu(id);
  if (!menu) {
    return;
  }
  if (ui::begin_menu(menu->label, !menu->items.empty())) {
    draw_menu_items(ctx, id);
    ui::end_menu();
  }
}

}  // namespace wm
