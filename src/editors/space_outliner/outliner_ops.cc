#include "editors/space_outliner/outliner_intern.hh"

#include "scene/scene.hh"
#include "wm/operator.hh"

namespace editors::outliner {

using namespace wm;

/* Collection operators. Named "outliner.*" as in Blender, where collections are made and
 * arranged in the Outliner. All take collection ids as int args. */

static Result changed(Context &ctx)
{
  ctx.doc.modified = true;
  ctx.notify({Category::Scene});
  return Result::Finished;
}

static bool has_collections(const Context &ctx)
{
  return !ctx.doc.scene.root.children.empty();
}

static scene::CollectionId collection_arg(const props::Values &args, const char *name)
{
  return scene::CollectionId(args.get<int>(name));
}

static void register_collection_new()
{
  OperatorType ot;
  ot.id = "outliner.collection_new";
  ot.label = "New Collection";
  ot.description = "Add a new collection inside the one that was clicked";
  ot.undo = true;
  /* 0 = inside the active collection. */
  ot.args.add_int("id", "Parent", base::NO_ID);
  ot.exec = [](Context &ctx, props::Values &args) {
    scene::Scene &scene = ctx.scene();
    scene::CollectionId parent = collection_arg(args, "id");
    if (parent == base::NO_ID) {
      parent = scene.active_collection;
    }
    if (scene::add_collection(scene, parent) == base::NO_ID) {
      return Result::Cancelled;
    }
    return changed(ctx);
  };
  register_operator(std::move(ot));
}

static void register_collection_delete()
{
  OperatorType ot;
  ot.id = "outliner.collection_delete";
  ot.label = "Delete";
  ot.description = "Delete the collection. What was in it moves up to its parent";
  ot.undo = true;
  ot.args.add_int("id", "Collection", base::NO_ID);
  ot.poll = has_collections;
  ot.exec = [](Context &ctx, props::Values &args) {
    if (!scene::remove_collection(ctx.scene(), collection_arg(args, "id"))) {
      return Result::Cancelled;
    }
    return changed(ctx);
  };
  register_operator(std::move(ot));
}

static void register_collection_rename()
{
  OperatorType ot;
  ot.id = "outliner.collection_rename";
  ot.label = "Rename Collection";
  ot.undo = true;
  ot.args.add_int("id", "Collection", base::NO_ID);
  ot.args.add_string("name", "Name");
  ot.exec = [](Context &ctx, props::Values &args) {
    const scene::CollectionId id = collection_arg(args, "id");
    const scene::Collection *c = scene::find_collection(ctx.scene(), id);
    const std::string name = args.get<std::string>("name");
    if (!c || c->name == name || !scene::rename_collection(ctx.scene(), id, name)) {
      return Result::Cancelled;
    }
    return changed(ctx);
  };
  register_operator(std::move(ot));
}

/* Clicking a collection: new objects go there. Not an undo step, as selecting is not. */
static void register_collection_activate()
{
  OperatorType ot;
  ot.id = "outliner.collection_activate";
  ot.label = "Set Active Collection";
  ot.args.add_int("id", "Collection", scene::ROOT_COLLECTION);
  ot.exec = [](Context &ctx, props::Values &args) {
    const scene::CollectionId id = collection_arg(args, "id");
    if (!scene::find_collection(ctx.scene(), id)) {
      return Result::Cancelled;
    }
    ctx.scene().active_collection = id;
    ctx.notify({Category::Scene});
    return Result::Finished;
  };
  register_operator(std::move(ot));
}

/* Dropping a collection on another one in the Outliner. */
static void register_collection_move()
{
  OperatorType ot;
  ot.id = "outliner.collection_move";
  ot.label = "Move Collection";
  ot.undo = true;
  ot.args.add_int("id", "Collection", base::NO_ID);
  ot.args.add_int("to", "Into", scene::ROOT_COLLECTION);
  ot.poll = has_collections;
  ot.exec = [](Context &ctx, props::Values &args) {
    scene::Scene &scene = ctx.scene();
    const scene::CollectionId id = collection_arg(args, "id");
    const scene::CollectionId to = collection_arg(args, "to");
    const scene::Collection *parent = scene::parent_collection(scene, id);
    if (parent && parent->id == to) {
      return Result::Cancelled; /* Already there: no undo step. */
    }
    if (!scene::move_collection(scene, id, to)) {
      return Result::Cancelled;
    }
    return changed(ctx);
  };
  register_operator(std::move(ot));
}

void register_operators()
{
  register_collection_new();
  register_collection_delete();
  register_collection_rename();
  register_collection_activate();
  register_collection_move();
}

}  // namespace editors::outliner
