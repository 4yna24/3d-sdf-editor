/* Click to select in the viewport, as in Blender:
 *
 *   Left click          select the object under the mouse. Click again at the same place:
 *                       the one behind it, then the next, then back to the front one.
 *   Shift + left click  add it to the selection; on the active object, take it out.
 *   Click on nothing    clear the selection.
 *
 * Picking marches the mouse's ray through the same SDF program the viewport draws, on the CPU
 * (sdf::raycast_all), so hidden objects cannot be clicked. The selection itself is changed by
 * "object.select", the operator the Outliner uses too. */

#include "editors/space_view3d/view3d_intern.hh"
#include "scene/sdf_program.hh"
#include "sdf/raycast.hh"
#include "wm/keymap.hh"
#include "wm/operator.hh"
#include "wm/window_manager.hh"

namespace editors::view3d {

using namespace wm;

/* The ray through the mouse position: from the camera, through that pixel. */
static base::vec3 mouse_ray(const ViewportCamera &camera, const base::Rect &rect, base::vec2 mouse)
{
  const base::vec2 ndc{(mouse.x - rect.x) / rect.w * 2.0f - 1.0f,
                       1.0f - (mouse.y - rect.y) / rect.h * 2.0f};
  const base::mat4 inv = glm::inverse(camera.projection(rect.w / rect.h) * camera.view_matrix());
  const base::vec4 near = inv * base::vec4(ndc, -1.0f, 1.0f);
  const base::vec4 far = inv * base::vec4(ndc, 1.0f, 1.0f);
  return glm::normalize(base::vec3(far) / far.w - base::vec3(near) / near.w);
}

static Result select_invoke(Context &ctx, props::Values &args, const Event &e)
{
  const base::Rect &rect = ctx.area->main;
  if (!rect.contains(e.mouse) || rect.w < 1.0f || rect.h < 1.0f) {
    return Result::PassThrough; /* A click on the header. */
  }
  const ViewportCamera &camera = *viewport_camera(ctx.area);
  const scene::Scene &scene = ctx.scene();
  const std::vector<sdf::RayHit> hits = sdf::raycast_all(
      scene::sdf_program(scene), camera.position, mouse_ray(camera, rect, e.mouse));
  const bool extend = args.get<bool>("extend");

  props::Values select;
  if (hits.empty()) {
    if (extend) {
      return Result::Cancelled;
    }
    select.set("id", int(base::NO_ID));
    return ctx.wm.run_operator("object.select", std::move(select));
  }

  /* The front one, or the one behind the active object when that one is under the mouse. */
  const scene::ObjectId active = scene.selection.active;
  size_t pick = 0;
  if (!extend && scene::is_selected(scene, active)) {
    for (size_t i = 0; i < hits.size(); i++) {
      if (hits[i].object_id == active) {
        pick = (i + 1) % hits.size();
        break;
      }
    }
  }
  const auto id = scene::ObjectId(hits[pick].object_id);
  select.set("id", int(id));
  if (extend && id == active && scene::is_selected(scene, id)) {
    return ctx.wm.run_operator("object.deselect", std::move(select));
  }
  select.set("extend", extend);
  return ctx.wm.run_operator("object.select", std::move(select));
}

void register_select_operator()
{
  OperatorType ot;
  ot.id = "view3d.select";
  ot.label = "Select";
  ot.description = "Select the object under the mouse; click again for the one behind it";
  ot.args.add_bool("extend", "Extend", false);
  ot.poll = [](const Context &ctx) { return viewport_camera(ctx.area) != nullptr; };
  ot.invoke = select_invoke;
  register_operator(std::move(ot));

  Keymap &km = keymap("View3D");
  km.add_mouse(MouseButton::Left, {}, "view3d.select");
  km.add_mouse(MouseButton::Left, {.shift = true}, "view3d.select").args.set("extend", true);
}

}  // namespace editors::view3d
