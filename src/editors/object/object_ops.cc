#include "editors/object/object_ops.hh"

#include "scene/scene.hh"
#include "wm/operator.hh"

namespace editors::object {

using namespace wm;

/* Select one object, or clear the selection when `id` is 0.
 * The Outliner runs it on click; the viewport will run it after picking (roadmap 6),
 * so both always behave the same. */
static void register_select()
{
  OperatorType ot;
  ot.id = "object.select";
  ot.label = "Select";
  ot.description = "Select an object (Shift: add to the selection)";
  ot.args.add_int("id", "Object", base::NO_ID);
  ot.args.add_bool("extend", "Extend", false);
  ot.exec = [](Context &ctx, props::Values &args) {
    const auto id = scene::ObjectId(args.get<int>("id"));
    if (id == base::NO_ID) {
      scene::deselect_all(ctx.scene());
    }
    else {
      scene::select(ctx.scene(), id, args.get<bool>("extend"));
    }
    ctx.notify({Category::Selection});
    return Result::Finished;
  };
  register_operator(std::move(ot));
}

void register_operators()
{
  register_select();
  /* TODO(roadmap 3/4):
   *   object.add       args: shape type. Uses scene::add_object(). undo = true.
   *   object.delete    poll: something is selected. undo = true.
   *   object.duplicate
   *   object.rename */
}

}  // namespace editors::object
