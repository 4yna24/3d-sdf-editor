#include "editors/space_outliner/space_outliner.hh"

#include <algorithm>
#include <cctype>
#include <vector>

#include "editors/space_outliner/outliner_intern.hh"
#include "scene/scene.hh"
#include "scene/scene_props.hh"
#include "ui/widgets.hh"
#include "wm/editor.hh"
#include "wm/menu.hh"
#include "wm/operator.hh"
#include "wm/screen.hh"
#include "wm/window_manager.hh"

namespace editors::outliner {

/* The Outliner only reads the scene. Every click runs an operator (object.select,
 * object.rename, ...), the same ones the viewport and hotkeys use.
 *
 *   click            select (Shift: add). On a collection: new objects go there.
 *   double click     rename in place. Enter or click elsewhere = keep, Esc = cancel.
 *   right click      a menu (registered, see register_type(); add items there).
 *   drag and drop    an object or collection onto a collection moves it in. Onto an object:
 *                    into that object's collection. Onto empty space: into the Scene Collection.
 *   eye icon         hide / show in the viewport ("props.set" on objects/<id>/visible).
 *                    A Boolean modifier still uses a hidden object.
 *
 * Rows are sorted by name (collections first), so there is no "drop between rows".
 * TODO(later): an eye on collections too. */

static constexpr const char *DRAG_OBJECT = "OUTLINER_OBJECT";
static constexpr const char *DRAG_COLLECTION = "OUTLINER_COLLECTION";

/* "Box 2" before "Box 10": runs of digits compare as numbers, letters ignore case. */
static bool natural_less(const std::string &a, const std::string &b)
{
  size_t i = 0, j = 0;
  while (i < a.size() && j < b.size()) {
    const auto ca = static_cast<unsigned char>(a[i]);
    const auto cb = static_cast<unsigned char>(b[j]);
    if (std::isdigit(ca) && std::isdigit(cb)) {
      size_t ei = i, ej = j;
      while (ei < a.size() && std::isdigit(static_cast<unsigned char>(a[ei]))) {
        ei++;
      }
      while (ej < b.size() && std::isdigit(static_cast<unsigned char>(b[ej]))) {
        ej++;
      }
      /* Compare without leading zeros: longer = bigger, else digit by digit. */
      size_t si = i, sj = j;
      while (si + 1 < ei && a[si] == '0') {
        si++;
      }
      while (sj + 1 < ej && b[sj] == '0') {
        sj++;
      }
      if (ei - si != ej - sj) {
        return ei - si < ej - sj;
      }
      const int c = a.compare(si, ei - si, b, sj, ej - sj);
      if (c != 0) {
        return c < 0;
      }
      i = ei;
      j = ej;
      continue;
    }
    const int la = std::tolower(ca), lb = std::tolower(cb);
    if (la != lb) {
      return la < lb;
    }
    i++;
    j++;
  }
  if (a.size() - i != b.size() - j) {
    return a.size() - i < b.size() - j;
  }
  return a < b; /* Same apart from case or zeros: any fixed order. */
}

class OutlinerEditor : public wm::Editor {
 public:
  enum class Kind { None, Object, Collection };

  void draw_main(wm::Context &ctx, wm::Rect) override
  {
    const scene::Scene &scene = ctx.scene();
    if (rename_.kind != Kind::None && !rename_target_exists(scene)) {
      rename_ = {}; /* Deleted (or undone) while being renamed. */
    }

    draw_collection(ctx, scene.root);

    /* The empty space below the rows. */
    if (ui::empty_space("##empty")) {
      props::Values args;
      args.set("id", int(base::NO_ID));
      ctx.wm.run_operator("object.select", std::move(args));
    }
    handle_drop(ctx, ui::drop_target({DRAG_OBJECT, DRAG_COLLECTION}), scene::ROOT_COLLECTION);
    context_menu(ctx, "OUTLINER_MT_context", int(scene::ROOT_COLLECTION));
  }

  bool on_notify(const wm::Notifier &n) override
  {
    /* Only names, the tree and the selection matter here; not shape values. */
    return n.category != wm::Category::Object || n.action != wm::Action::Changed;
  }

  /** Show a text field in place of the row's name. Double click, or the menu's "Rename". */
  void start_rename(const scene::Scene &scene, Kind kind, int id)
  {
    rename_ = {kind, id, {}, true};
    if (kind == Kind::Object) {
      const scene::Object *ob = scene::find_object(scene, scene::ObjectId(id));
      rename_.text = ob ? ob->name : std::string();
    }
    else if (kind == Kind::Collection) {
      const scene::Collection *c = scene::find_collection(scene, scene::CollectionId(id));
      rename_.text = c ? c->name : std::string();
    }
    if (!rename_target_exists(scene) ||
        (kind == Kind::Collection && id == int(scene::ROOT_COLLECTION))) {
      rename_ = {};
    }
  }

 private:
  struct Rename {
    Kind kind = Kind::None;
    int id = 0;
    std::string text;
    bool start = false; /* First frame: the field takes the keyboard focus. */
  };
  Rename rename_;

  bool renaming(Kind kind, int id) const
  {
    return rename_.kind == kind && rename_.id == id;
  }

  bool rename_target_exists(const scene::Scene &scene) const
  {
    if (rename_.kind == Kind::Object) {
      return scene::find_object(scene, scene::ObjectId(rename_.id)) != nullptr;
    }
    return scene::find_collection(scene, scene::CollectionId(rename_.id)) != nullptr;
  }

  /* The text field, on the same line as the row drawn just before (drawn without a label). */
  void draw_rename_field(wm::Context &ctx)
  {
    ui::same_line();
    const ui::EditResult result = ui::rename_field(rename_.text, rename_.start);
    rename_.start = false;
    if (result == ui::EditResult::Editing) {
      return;
    }
    if (result == ui::EditResult::Confirm) {
      props::Values args;
      args.set("id", rename_.id);
      args.set("name", rename_.text);
      ctx.wm.run_operator(
          rename_.kind == Kind::Object ? "object.rename" : "outliner.collection_rename",
          std::move(args));
    }
    rename_ = {};
  }

  /* The right click menu of the row drawn last. `id` (the object or collection) goes to every
   * item, so "Delete" knows what was clicked. */
  static void context_menu(wm::Context &ctx, const char *menu, int id)
  {
    if (ui::begin_context_menu()) {
      props::Values args;
      args.set("id", id);
      wm::draw_menu_items(ctx, menu, args);
      ui::end_context_menu();
    }
  }

  /* Something dropped on a row of collection `into` (or on the collection itself). */
  static void handle_drop(wm::Context &ctx, const ui::Drop &drop, scene::CollectionId into)
  {
    if (!drop) {
      return;
    }
    props::Values args;
    args.set("id", drop.id);
    if (drop.type == DRAG_OBJECT) {
      args.set("collection", int(into));
      ctx.wm.run_operator("object.move_to_collection", std::move(args));
    }
    else {
      args.set("to", int(into));
      ctx.wm.run_operator("outliner.collection_move", std::move(args));
    }
  }

  /* Collections get negative row ids (-1, -2, ...) so they never clash with objects (1, 2, ...). */
  void draw_collection(wm::Context &ctx, const scene::Collection &collection)
  {
    const scene::Scene &scene = ctx.scene();
    const int row = -int(collection.id);
    const bool is_root = collection.id == scene::ROOT_COLLECTION;
    const bool editing = renaming(Kind::Collection, int(collection.id));

    /* The active collection is highlighted, except the root: it is active most of the time. */
    const bool open = ui::begin_tree(editing ? std::string() : collection.name,
                                     row,
                                     !is_root && collection.id == scene.active_collection);
    if (!editing) {
      if (ui::item_double_clicked() && !is_root) {
        start_rename(scene, Kind::Collection, int(collection.id));
      }
      else if (ui::item_clicked()) {
        props::Values args;
        args.set("id", int(collection.id));
        ctx.wm.run_operator("outliner.collection_activate", std::move(args));
      }
      if (!is_root) {
        ui::drag_source(DRAG_COLLECTION, int(collection.id), collection.name);
      }
      handle_drop(ctx, ui::drop_target({DRAG_OBJECT, DRAG_COLLECTION}), collection.id);
      context_menu(ctx,
                   is_root ? "OUTLINER_MT_context" : "OUTLINER_MT_collection",
                   int(collection.id));
    }
    if (renaming(Kind::Collection, int(collection.id))) {
      draw_rename_field(ctx);
    }
    if (!open) {
      return;
    }

    /* Collections first, then objects, each sorted by name. */
    std::vector<const scene::Collection *> children;
    for (const scene::Collection &child : collection.children) {
      children.push_back(&child);
    }
    std::ranges::sort(children, [](const auto *a, const auto *b) {
      return natural_less(a->name, b->name);
    });
    for (const scene::Collection *child : children) {
      draw_collection(ctx, *child);
    }

    std::vector<const scene::Object *> objects;
    for (const scene::ObjectId id : collection.objects) {
      if (const scene::Object *ob = scene::find_object(scene, id)) {
        objects.push_back(ob);
      }
    }
    std::ranges::sort(objects, [](const auto *a, const auto *b) {
      return natural_less(a->name, b->name);
    });
    for (const scene::Object *ob : objects) {
      draw_object(ctx, *ob, collection.id);
    }

    ui::end_tree();
  }

  void draw_object(wm::Context &ctx, const scene::Object &ob, scene::CollectionId holder)
  {
    const scene::Scene &scene = ctx.scene();
    const int id = int(ob.id);
    const bool editing = renaming(Kind::Object, id);

    const bool clicked =
        ui::tree_item(editing ? std::string() : ob.name, id, scene::is_selected(scene, ob.id));
    if (editing) {
      draw_rename_field(ctx);
      return;
    }
    if (ui::item_double_clicked()) {
      start_rename(scene, Kind::Object, id);
    }
    else if (clicked) {
      props::Values args;
      args.set("id", id);
      args.set("extend", ui::shift_down());
      ctx.wm.run_operator("object.select", std::move(args));
    }
    ui::drag_source(DRAG_OBJECT, id, ob.name);
    handle_drop(ctx, ui::drop_target({DRAG_OBJECT, DRAG_COLLECTION}), holder);
    context_menu(ctx, "OUTLINER_MT_object", id);

    if (ui::eye_toggle(id, ob.visible)) {
      props::Values args;
      args.set("path", scene::object_path(ob.id) + "/visible");
      args.set("value", !ob.visible);
      ctx.wm.run_operator("props.set", std::move(args));
    }
  }
};

/* "Rename" in the right click menu: starts the text field in the Outliner the menu came from. */
static void register_item_rename()
{
  wm::OperatorType ot;
  ot.id = "outliner.item_rename";
  ot.label = "Rename";
  ot.description = "Rename the item (or double click it)";
  ot.args.add_int("id", "Item", base::NO_ID);
  ot.args.add_string("kind", "Kind", "OBJECT");
  ot.poll = [](const wm::Context &ctx) {
    return ctx.area && dynamic_cast<OutlinerEditor *>(ctx.area->editor.get());
  };
  ot.exec = [](wm::Context &ctx, props::Values &args) {
    auto *outliner = dynamic_cast<OutlinerEditor *>(ctx.area->editor.get());
    const bool collection = args.get<std::string>("kind") == "COLLECTION";
    outliner->start_rename(ctx.scene(),
                           collection ? OutlinerEditor::Kind::Collection
                                      : OutlinerEditor::Kind::Object,
                           args.get<int>("id"));
    ctx.notify({wm::Category::Scene});
    return wm::Result::Finished;
  };
  wm::register_operator(std::move(ot));
}

void register_type()
{
  wm::register_editor_type({
      .id = "OUTLINER",
      .label = "Outliner",
      .icon = "OL",
      .keymap = "Outliner",
      .create = [] { return std::make_unique<OutlinerEditor>(); },
  });

  register_operators();
  register_item_rename();

  /* Right click menus. Items are operator ids: to add an item, add its id here. Items whose
   * operator does not exist yet (Copy, Paste) are shown greyed out. Every item gets the clicked
   * row's id as "id". */
  props::Values kind_collection;
  kind_collection.set("kind", std::string("COLLECTION"));

  wm::register_menu({"OUTLINER_MT_object",
                     "Object",
                     {{"object.copy", {}, "Copy"},
                      {"object.paste", {}, "Paste"},
                      "-",
                      "object.duplicate",
                      "object.delete",
                      "-",
                      "object.select",
                      "object.deselect",
                      "-",
                      "outliner.item_rename"}});
  wm::register_menu({"OUTLINER_MT_collection",
                     "Collection",
                     {"outliner.collection_new",
                      "-",
                      {"outliner.item_rename", kind_collection},
                      "outliner.collection_delete"}});
  /* The Scene Collection and empty space. */
  wm::register_menu({"OUTLINER_MT_context", "Outliner", {"outliner.collection_new"}});
}

}  // namespace editors::outliner
