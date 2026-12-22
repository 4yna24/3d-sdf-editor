#include "editors/object/object_ops.hh"

#include <vector>

#include "scene/scene.hh"
#include "scene/shape_type.hh"
#include "wm/keymap.hh"
#include "wm/operator.hh"

namespace editors::object {

using namespace wm;

/* What delete, duplicate and move work on. With an `id` (a right click in the Outliner): that
 * object, and when it is selected, all selected ones, as Blender's Outliner does.
 * Without one (a hotkey): the selection. */
static std::vector<scene::ObjectId> targets(const scene::Scene &scene, const props::Values &args)
{
  const auto id = scene::ObjectId(args.get<int>("id"));
  if (id != base::NO_ID && !scene::is_selected(scene, id)) {
    return scene::find_object(scene, id) ? std::vector{id} : std::vector<scene::ObjectId>{};
  }
  return {scene.selection.selected.begin(), scene.selection.selected.end()};
}

static bool has_objects(const Context &ctx)
{
  return !ctx.doc.scene.objects.empty();
}

/* ------------------------------------------------------------------------------------------ */
/* Selection. */

/* Select one object, or clear the selection when `id` is 0.
 * The Outliner runs it on click, the viewport after picking, so both behave the same.
 * A selection change is an undo step, as in Blender; no change, no step. */
static void register_select()
{
  OperatorType ot;
  ot.id = "object.select";
  ot.label = "Select";
  ot.description = "Select an object (Shift: add to the selection)";
  ot.undo = true;
  ot.args.add_int("id", "Object", base::NO_ID);
  ot.args.add_bool("extend", "Extend", false);
  ot.exec = [](Context &ctx, props::Values &args) {
    const scene::Selection before = ctx.scene().selection;
    const auto id = scene::ObjectId(args.get<int>("id"));
    if (id == base::NO_ID) {
      scene::deselect_all(ctx.scene());
    }
    else {
      scene::select(ctx.scene(), id, args.get<bool>("extend"));
    }
    if (ctx.scene().selection == before) {
      return Result::Cancelled;
    }
    ctx.notify({Category::Selection});
    return Result::Finished;
  };
  register_operator(std::move(ot));
}

static void register_deselect()
{
  OperatorType ot;
  ot.id = "object.deselect";
  ot.label = "Deselect";
  ot.description = "Take the object out of the selection";
  ot.undo = true;
  ot.args.add_int("id", "Object", base::NO_ID);
  ot.exec = [](Context &ctx, props::Values &args) {
    const auto id = scene::ObjectId(args.get<int>("id"));
    if (!scene::is_selected(ctx.scene(), id)) {
      return Result::Cancelled;
    }
    scene::deselect(ctx.scene(), id);
    ctx.notify({Category::Selection});
    return Result::Finished;
  };
  register_operator(std::move(ot));
}

/* ------------------------------------------------------------------------------------------ */
/* Adding. New objects go into the active collection, at the origin, and become the selection. */

static Result finish_add(Context &ctx, scene::ObjectId id)
{
  scene::select(ctx.scene(), id, false);
  ctx.doc.modified = true;
  ctx.notify({Category::Object, Action::Added, id});
  ctx.notify({Category::Selection});
  return Result::Finished;
}

static void register_shape_add()
{
  OperatorType ot;
  ot.id = "object.shape_add";
  ot.label = "Add Shape";
  ot.description = "Add an SDF shape";
  ot.undo = true;
  ot.args.add_string("shape", "Shape", "sphere");
  ot.exec = [](Context &ctx, props::Values &args) {
    const scene::ShapeType *type = scene::shape_types().find(args.get<std::string>("shape"));
    if (!type) {
      return Result::Cancelled;
    }
    scene::Scene &scene = ctx.scene();
    const scene::ObjectId id =
        scene::add_object(scene, type->label, scene::new_shape(type->id), scene.active_collection)
            .id;
    return finish_add(ctx, id);
  };
  register_operator(std::move(ot));
}

static void register_light_add()
{
  OperatorType ot;
  ot.id = "object.light_add";
  ot.label = "Add Light";
  ot.description = "Add a light";
  ot.undo = true;
  ot.args.add_string("type", "Type", "POINT");
  ot.exec = [](Context &ctx, props::Values &args) {
    const bool sun = args.get<std::string>("type") == "SUN";
    scene::Light light;
    light.type = sun ? scene::Light::Type::Sun : scene::Light::Type::Point;
    scene::Scene &scene = ctx.scene();
    const scene::ObjectId id =
        scene::add_object(scene, sun ? "Sun" : "Point", light, scene.active_collection).id;
    return finish_add(ctx, id);
  };
  register_operator(std::move(ot));
}

/* ------------------------------------------------------------------------------------------ */
/* Changing. */

static void register_delete()
{
  OperatorType ot;
  ot.id = "object.delete";
  ot.label = "Delete";
  ot.description = "Delete the selected objects";
  ot.undo = true;
  ot.args.add_int("id", "Object", base::NO_ID);
  ot.poll = has_objects;
  ot.exec = [](Context &ctx, props::Values &args) {
    const std::vector<scene::ObjectId> ids = targets(ctx.scene(), args);
    if (ids.empty()) {
      return Result::Cancelled;
    }
    for (const scene::ObjectId id : ids) {
      scene::remove_object(ctx.scene(), id);
      ctx.notify({Category::Object, Action::Removed, id});
    }
    ctx.notify({Category::Selection});
    ctx.doc.modified = true;
    return Result::Finished;
  };
  register_operator(std::move(ot));
}

static void register_duplicate()
{
  OperatorType ot;
  ot.id = "object.duplicate";
  ot.label = "Duplicate";
  ot.description = "Copy the selected objects; the copies become the selection";
  ot.undo = true;
  ot.args.add_int("id", "Object", base::NO_ID);
  ot.poll = has_objects;
  ot.exec = [](Context &ctx, props::Values &args) {
    scene::Scene &scene = ctx.scene();
    const std::vector<scene::ObjectId> ids = targets(scene, args);
    if (ids.empty()) {
      return Result::Cancelled;
    }
    scene::deselect_all(scene);
    for (const scene::ObjectId id : ids) {
      const scene::ObjectId copy = scene::duplicate_object(scene, id);
      scene::select(scene, copy, true);
      ctx.notify({Category::Object, Action::Added, copy});
    }
    ctx.notify({Category::Selection});
    ctx.doc.modified = true;
    return Result::Finished;
  };
  register_operator(std::move(ot));
}

/* The Outliner runs it when a rename is confirmed. A taken name gets a number (".001"). */
static void register_rename()
{
  OperatorType ot;
  ot.id = "object.rename";
  ot.label = "Rename";
  ot.description = "Give the object a new name";
  ot.undo = true;
  ot.args.add_int("id", "Object", base::NO_ID);
  ot.args.add_string("name", "Name");
  ot.exec = [](Context &ctx, props::Values &args) {
    const auto id = scene::ObjectId(args.get<int>("id"));
    const scene::Object *ob = scene::find_object(ctx.scene(), id);
    const std::string name = args.get<std::string>("name");
    if (!ob || ob->name == name || !scene::rename_object(ctx.scene(), id, name)) {
      return Result::Cancelled;
    }
    ctx.doc.modified = true;
    ctx.notify({Category::Scene});
    return Result::Finished;
  };
  register_operator(std::move(ot));
}

/* Dropping objects on a collection in the Outliner. */
static void register_move_to_collection()
{
  OperatorType ot;
  ot.id = "object.move_to_collection";
  ot.label = "Move to Collection";
  ot.description = "Move the selected objects into a collection";
  ot.undo = true;
  ot.args.add_int("id", "Object", base::NO_ID);
  ot.args.add_int("collection", "Collection", scene::ROOT_COLLECTION);
  ot.poll = has_objects;
  ot.exec = [](Context &ctx, props::Values &args) {
    scene::Scene &scene = ctx.scene();
    const auto to = scene::CollectionId(args.get<int>("collection"));
    bool moved = false;
    for (const scene::ObjectId id : targets(scene, args)) {
      const scene::Collection *holder = scene::object_collection(scene, id);
      if (holder && holder->id != to) { /* Already there: not a change, no undo step. */
        moved |= scene::move_object(scene, id, to);
      }
    }
    if (!moved) {
      return Result::Cancelled;
    }
    ctx.doc.modified = true;
    ctx.notify({Category::Scene});
    return Result::Finished;
  };
  register_operator(std::move(ot));
}

void register_operators()
{
  register_select();
  register_deselect();
  register_shape_add();
  register_light_add();
  register_delete();
  register_duplicate();
  register_rename();
  register_move_to_collection();
  register_modifier_operators();
  /* TODO(later): object.copy, object.paste (a clipboard of objects). Menus already list them,
   * greyed out until they exist. */

  for (const char *km_id : {"View3D", "Outliner"}) {
    Keymap &km = keymap(km_id);
    km.add_key(Key::X, {}, "object.delete");
    km.add_key(Key::Delete, {}, "object.delete");
    km.add_key(Key::D, {.shift = true}, "object.duplicate");
  }
}

}  // namespace editors::object
