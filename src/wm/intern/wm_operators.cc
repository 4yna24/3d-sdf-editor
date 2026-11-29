#include "wm/wm_operators.hh"

#include "wm/keymap.hh"
#include "scene/scene_props.hh"
#include "wm/operator.hh"
#include "wm/window_manager.hh"

namespace wm {

static void register_quit()
{
  OperatorType ot;
  ot.id = "wm.quit";
  ot.label = "Quit";
  ot.description = "Quit the program";
  ot.exec = [](Context &ctx, props::Values &) {
    /* TODO: ask first when the document has unsaved changes. */
    ctx.wm.quit();
    return Result::Finished;
  };
  register_operator(std::move(ot));
}

static void register_undo()
{
  OperatorType ot;
  ot.id = "edit.undo";
  ot.label = "Undo";
  ot.poll = [](const Context &ctx) { return ctx.wm.undo_stack().can_undo(); };
  ot.exec = [](Context &ctx, props::Values &) {
    if (!ctx.wm.undo_stack().undo(ctx.scene())) {
      return Result::Cancelled;
    }
    ctx.notify({Category::All});
    return Result::Finished;
  };
  register_operator(std::move(ot));
}

static void register_redo()
{
  OperatorType ot;
  ot.id = "edit.redo";
  ot.label = "Redo";
  ot.poll = [](const Context &ctx) { return ctx.wm.undo_stack().can_redo(); };
  ot.exec = [](Context &ctx, props::Values &) {
    if (!ctx.wm.undo_stack().redo(ctx.scene())) {
      return Result::Cancelled;
    }
    ctx.notify({Category::All});
    return Result::Finished;
  };
  register_operator(std::move(ot));
}

/* Change any value by its path. Every number field in the UI runs this, so redraws (and later
 * undo and scripting) are written once, here.
 * TODO(roadmap 3): undo. Dragging runs this every frame, so it must make one step on release. */
static void register_props_set()
{
  OperatorType ot;
  ot.id = "props.set";
  ot.label = "Set Value";
  ot.args.add_string("path", "Path");
  ot.exec = [](Context &ctx, props::Values &args) {
    const props::Value *value = args.find("value");
    if (!value) {
      return Result::Cancelled;
    }
    const scene::ObjectId id =
        scene::set_property(ctx.scene(), args.get<std::string>("path"), *value);
    if (id == base::NO_ID) {
      return Result::Cancelled;
    }
    ctx.doc.modified = true;
    ctx.notify({Category::Object, Action::Changed, id});
    return Result::Finished;
  };
  register_operator(std::move(ot));
}

void register_types()
{
  register_quit();
  register_undo();
  register_redo();
  register_props_set();

  Keymap &km = keymap("Window");
  km.add_key(Key::Q, {.ctrl = true}, "wm.quit");
  km.add_key(Key::Z, {.ctrl = true}, "edit.undo");
  km.add_key(Key::Z, {.ctrl = true, .shift = true}, "edit.redo");
}

}  // namespace wm
