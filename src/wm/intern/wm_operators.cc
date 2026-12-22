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
    if (!ctx.wm.undo()) {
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
    if (!ctx.wm.redo()) {
      return Result::Cancelled;
    }
    ctx.notify({Category::All});
    return Result::Finished;
  };
  register_operator(std::move(ot));
}

/* Open a menu at the mouse. Blender's name; Shift+A in the viewport runs it for the Add menu. */
static void register_call_menu()
{
  OperatorType ot;
  ot.id = "wm.call_menu";
  ot.label = "Call Menu";
  ot.args.add_string("name", "Menu");
  ot.exec = [](Context &ctx, props::Values &args) {
    ctx.wm.call_menu(args.get<std::string>("name"));
    return Result::Finished;
  };
  register_operator(std::move(ot));
}

/* The Adjust Last Operation panel changed a value: run the last operator again with it. */
static void register_redo_last()
{
  OperatorType ot;
  ot.id = "screen.redo_last";
  ot.label = "Adjust Last Operation";
  ot.exec = [](Context &ctx, props::Values &) {
    if (!ctx.wm.repeat_last(ctx)) {
      return Result::Cancelled;
    }
    ctx.notify({Category::All});
    return Result::Finished;
  };
  register_operator(std::move(ot));
}

/* Change any value by its path. Every number field in the UI runs this, so redraws, undo (and
 * later scripting) are written once, here. Dragging runs it every frame; wm merges those into
 * one undo step (WindowManager::operator_finished). */
static void register_props_set()
{
  OperatorType ot;
  ot.id = "props.set";
  ot.label = "Set Value";
  ot.undo = true;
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
  register_redo_last();
  register_call_menu();
  register_props_set();

  Keymap &km = keymap("Window");
  km.add_key(Key::Q, {.ctrl = true}, "wm.quit");
  km.add_key(Key::Z, {.ctrl = true}, "edit.undo");
  km.add_key(Key::Z, {.ctrl = true, .shift = true}, "edit.redo");
}

}  // namespace wm
