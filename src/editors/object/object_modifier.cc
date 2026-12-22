#include "editors/object/object_ops.hh"

#include <algorithm>
#include <functional>

#include "scene/modifier_type.hh"
#include "scene/scene.hh"
#include "wm/operator.hh"

namespace editors::object {

using namespace wm;

/* Modifier operators, named as in Blender (object_modifier.cc there). They work on the active
 * object, the one the Properties editor shows, and find the modifier by its name ("modifier"). */

static bool active_is_shape(const Context &ctx)
{
  const scene::Object *ob =
      scene::find_object(ctx.doc.scene, ctx.doc.scene.selection.active);
  return ob && std::holds_alternative<scene::SdfShape>(ob->data);
}

static Result modifier_changed(Context &ctx)
{
  ctx.doc.modified = true;
  /* All objects: other objects that use this one through a Boolean change too. */
  ctx.notify({Category::Object, Action::Changed});
  return Result::Finished;
}

/* An operator that runs `fn(scene, active object, modifier name)` and is done when it is true. */
static void register_simple(const char *id,
                            const char *label,
                            const char *description,
                            std::function<bool(scene::Scene &, scene::ObjectId, const std::string &)> fn)
{
  OperatorType ot;
  ot.id = id;
  ot.label = label;
  ot.description = description;
  ot.undo = true;
  ot.args.add_string("modifier", "Modifier");
  ot.poll = active_is_shape;
  ot.exec = [fn](Context &ctx, props::Values &args) {
    scene::Scene &scene = ctx.scene();
    if (!fn(scene, scene.selection.active, args.get<std::string>("modifier"))) {
      return Result::Cancelled;
    }
    return modifier_changed(ctx);
  };
  register_operator(std::move(ot));
}

static int modifier_index(const scene::Scene &scene, scene::ObjectId id, const std::string &name)
{
  const scene::Object *ob = scene::find_object(scene, id);
  for (size_t i = 0; ob && i < ob->modifiers.size(); i++) {
    if (ob->modifiers[i].name == name) {
      return int(i);
    }
  }
  return -1;
}

static void register_modifier_add()
{
  OperatorType ot;
  ot.id = "object.modifier_add";
  ot.label = "Add Modifier";
  ot.description = "Add a modifier to the active object";
  ot.undo = true;
  ot.args.add_string("type", "Type", "BOOLEAN");
  ot.poll = active_is_shape;
  ot.exec = [](Context &ctx, props::Values &args) {
    scene::Scene &scene = ctx.scene();
    if (!scene::add_modifier(scene, scene.selection.active, args.get<std::string>("type"))) {
      return Result::Cancelled;
    }
    return modifier_changed(ctx);
  };
  register_operator(std::move(ot));
}

/* Move to a place in the stack: 0 = first, -1 = last (Blender's "Move to First / Last"). */
static void register_modifier_move_to_index()
{
  OperatorType ot;
  ot.id = "object.modifier_move_to_index";
  ot.label = "Move to Index";
  ot.undo = true;
  ot.args.add_string("modifier", "Modifier");
  ot.args.add_int("index", "Index", 0);
  ot.poll = active_is_shape;
  ot.exec = [](Context &ctx, props::Values &args) {
    scene::Scene &scene = ctx.scene();
    const std::string name = args.get<std::string>("modifier");
    const int from = modifier_index(scene, scene.selection.active, name);
    const int count = int(scene::find_object(scene, scene.selection.active)->modifiers.size());
    int to = args.get<int>("index");
    to = to < 0 ? count - 1 : std::min(to, count - 1);
    if (from < 0 || from == to) {
      return Result::Cancelled;
    }
    scene::move_modifier(scene, scene.selection.active, name, to);
    return modifier_changed(ctx);
  };
  register_operator(std::move(ot));
}

void register_modifier_operators()
{
  register_modifier_add();
  register_modifier_move_to_index();
  register_simple("object.modifier_remove",
                  "Delete",
                  "Remove the modifier",
                  [](scene::Scene &s, scene::ObjectId id, const std::string &name) {
                    return scene::remove_modifier(s, id, name);
                  });
  register_simple("object.modifier_copy",
                  "Duplicate",
                  "Copy the modifier, right below it",
                  [](scene::Scene &s, scene::ObjectId id, const std::string &name) {
                    return scene::duplicate_modifier(s, id, name) != nullptr;
                  });
  register_simple("object.modifier_move_up",
                  "Move Up",
                  "Move the modifier one up: it is applied earlier",
                  [](scene::Scene &s, scene::ObjectId id, const std::string &name) {
                    const int i = modifier_index(s, id, name);
                    return i > 0 && scene::move_modifier(s, id, name, i - 1);
                  });
  register_simple("object.modifier_move_down",
                  "Move Down",
                  "Move the modifier one down: it is applied later",
                  [](scene::Scene &s, scene::ObjectId id, const std::string &name) {
                    const int i = modifier_index(s, id, name);
                    const scene::Object *ob = scene::find_object(s, id);
                    return i >= 0 && i + 1 < int(ob->modifiers.size()) &&
                           scene::move_modifier(s, id, name, i + 1);
                  });
}

}  // namespace editors::object
