#include "editors/space_outliner/space_outliner.hh"

#include "scene/scene.hh"
#include "ui/widgets.hh"
#include "wm/editor.hh"
#include "wm/window_manager.hh"

namespace editors::outliner {

/* The Outliner only reads the scene. A click does not change the selection itself: it runs the
 * "object.select" operator, the same one the viewport will use.
 * TODO(roadmap 4): double click renames, eye icon hides,
 *                  right click menu (Delete, Duplicate, New Collection). */
class OutlinerEditor : public wm::Editor {
 public:
  void draw_main(wm::Context &ctx, wm::Rect) override
  {
    int next_collection_id = -1;
    draw_collection(ctx, ctx.scene().root, next_collection_id);
  }

  bool on_notify(const wm::Notifier &n) override
  {
    /* Only names, the tree and the selection matter here; not shape values. */
    return n.category != wm::Category::Object || n.action != wm::Action::Changed;
  }

 private:
  /* Collections get negative ids (-1, -2, ...) so they never clash with object ids (1, 2, ...). */
  static void draw_collection(wm::Context &ctx,
                              const scene::Collection &collection,
                              int &next_collection_id)
  {
    const scene::Scene &scene = ctx.scene();
    if (!ui::begin_tree(collection.name, next_collection_id--)) {
      return;
    }
    for (const scene::Collection &child : collection.children) {
      draw_collection(ctx, child, next_collection_id);
    }
    for (const scene::ObjectId id : collection.objects) {
      const scene::Object *ob = scene::find_object(scene, id);
      if (!ob) {
        continue;
      }
      if (ui::tree_item(ob->name, int(id), scene::is_selected(scene, id))) {
        props::Values args;
        args.set("id", int(id));
        args.set("extend", ui::shift_down());
        ctx.wm.run_operator("object.select", std::move(args));
      }
    }
    ui::end_tree();
  }
};

void register_type()
{
  wm::register_editor_type({
      .id = "OUTLINER",
      .label = "Outliner",
      .icon = "OL",
      .keymap = "Outliner",
      .create = [] { return std::make_unique<OutlinerEditor>(); },
  });
}

}  // namespace editors::outliner
