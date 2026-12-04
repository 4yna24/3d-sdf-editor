#include <string>
#include <vector>

#include "editors/space_properties/properties_intern.hh"
#include "scene/modifier_type.hh"
#include "scene/scene_props.hh"
#include "ui/widgets.hh"
#include "wm/menu.hh"
#include "wm/window_manager.hh"

namespace editors::properties {

/* The Modifiers tab, as in Blender:
 *
 *   [        Add Modifier        ]      opens a panel: one column per category
 *   ▾ [x] [Boolean          ] v  X      header: open/close, show in viewport, name, menu, delete
 *         Operation  [Intersect|Union|Difference]
 *         Operand    [Object|Collection]
 *         Object     [Cube           ▾]
 *         Blend      0.200 m
 *   ▸ [x] [Round            ] v  X
 *
 * The stack runs top to bottom. Everything here only reads the scene and runs operators. */

/* One menu per category ("Generate", "Deform"), built from the modifier registry, so a new
 * modifier type shows up here by itself. */
static std::vector<std::string> &category_menus()
{
  static std::vector<std::string> ids;
  return ids;
}

void register_modifier_menus()
{
  std::vector<wm::MenuType> menus;
  for (const scene::ModifierType &type : scene::modifier_types().all()) {
    wm::MenuType *menu = nullptr;
    for (wm::MenuType &m : menus) {
      if (m.label == type.category) {
        menu = &m;
      }
    }
    if (!menu) {
      menu = &menus.emplace_back();
      menu->id = "OBJECT_MT_modifier_add_" + type.category;
      menu->label = type.category;
    }
    props::Values args;
    args.set("type", type.id);
    menu->items.emplace_back("object.modifier_add", std::move(args), type.label);
  }
  for (wm::MenuType &m : menus) {
    category_menus().push_back(m.id);
    wm::register_menu(std::move(m));
  }

  /* The "v" menu on each modifier's header. Every item gets the modifier's name. */
  props::Values first, last;
  first.set("index", 0);
  last.set("index", -1);
  wm::register_menu({"OBJECT_MT_modifier_extra",
                     "Modifier",
                     {"object.modifier_copy",
                      "-",
                      {"object.modifier_move_to_index", first, "Move to First"},
                      {"object.modifier_move_to_index", last, "Move to Last"},
                      "object.modifier_move_up",
                      "object.modifier_move_down"}});
}

/* The small panel of the Add Modifier button: categories side by side. */
static void draw_add_panel(wm::Context &ctx)
{
  const std::vector<std::string> &ids = category_menus();
  if (!ui::begin_menu_columns("##modifier_add", int(ids.size()))) {
    return;
  }
  for (const std::string &id : ids) {
    ui::next_menu_column();
    if (const wm::MenuType *menu = wm::find_menu(id)) {
      ui::menu_heading(menu->label);
    }
    wm::draw_menu_items(ctx, id);
  }
  ui::end_menu_columns();
}

static void draw_modifier(wm::Context &ctx, const scene::Object &ob, size_t index)
{
  const scene::Modifier &m = ob.modifiers[index];
  const std::string path = scene::modifier_path(ob.id, index);
  props::Values by_name;
  by_name.set("modifier", m.name);

  ui::push_id(int(index));

  /* Header line. */
  const bool open = ui::panel_header("##panel", m.show_expanded);
  if (open != m.show_expanded) {
    set_value(ctx, path + "/show_expanded", open);
  }
  ui::same_line();
  bool on = m.show_viewport;
  if (ui::checkbox("##show_viewport", on)) {
    set_value(ctx, path + "/show_viewport", on);
  }
  ui::tooltip("Show in viewport");
  ui::same_line();
  std::string name = m.name;
  const float buttons = ui::small_button_width("v") + ui::small_button_width("X");
  if (ui::text_field("##name", name, ui::available_width() - buttons)) {
    set_value(ctx, path + "/name", name);
  }
  ui::same_line();
  if (ui::begin_dropdown("v")) {
    wm::draw_menu_items(ctx, "OBJECT_MT_modifier_extra", by_name);
    ui::end_dropdown();
  }
  ui::same_line();
  if (ui::small_button("X")) {
    ctx.wm.run_operator("object.modifier_remove", by_name);
  }
  ui::tooltip("Delete the modifier");

  /* Its settings. */
  if (open) {
    draw_struct(ctx, path + "/settings");
    ui::spacing();
  }
  ui::pop_id();
}

void draw_modifiers_tab(wm::Context &ctx)
{
  const scene::Object &ob = *ctx.active_object();
  ui::label(ob.name);
  if (ui::begin_dropdown("Add Modifier", -1.0f)) {
    draw_add_panel(ctx);
    ui::end_dropdown();
  }
  if (ob.modifiers.empty()) {
    ui::label_dim("No modifiers. They run top to bottom.");
  }
  for (size_t i = 0; i < ob.modifiers.size(); i++) {
    draw_modifier(ctx, ob, i);
  }
}

}  // namespace editors::properties
