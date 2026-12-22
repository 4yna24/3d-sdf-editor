/* Moving the view with the mouse, as in Blender. All of it works around the camera's pivot
 * (see camera.hh):
 *
 *   Middle mouse drag          view3d.orbit           turn around the pivot
 *   Shift + middle mouse drag  view3d.pan             move up/down/left/right, never forward
 *   Wheel                      view3d.zoom            move toward / away from the pivot
 *   Numpad . (or .)            view3d.view_selected   the selection becomes the pivot, framed
 *
 * Orbit and pan are modal operators, like fly mode: they get every event until the middle
 * button goes up. The mouse is captured meanwhile, so a drag never stops at the screen edge. */

#include <algorithm>
#include <cmath>

#include "editors/space_view3d/view3d_intern.hh"
#include "platform/platform.hh"
#include "scene/scene.hh"
#include "wm/keymap.hh"
#include "wm/operator.hh"
#include "wm/window_manager.hh"

namespace editors::view3d {

using namespace wm;

static constexpr float ORBIT_SPEED = 0.006f; /* Radians per pixel of mouse movement. */
static constexpr float ZOOM_STEP = 1.2f;     /* One wheel step changes the distance this much. */

static bool has_camera(const Context &ctx)
{
  return ctx.window && viewport_camera(ctx.area) != nullptr;
}

static Result drag_start(Context &ctx, props::Values &)
{
  platform::set_mouse_captured(ctx.window->native, true);
  return Result::Running;
}

/* Calls `move(camera, mouse delta)` for every mouse move, until the middle button goes up. */
template<class Move> static auto drag_modal(Move move)
{
  return [move](Context &ctx, props::Values &, const Event &e) {
    ViewportCamera *camera = viewport_camera(ctx.area);
    if (!camera || (e.type == EventType::MouseUp && e.button == MouseButton::Middle)) {
      platform::set_mouse_captured(ctx.window->native, false);
      return Result::Finished;
    }
    if (e.type == EventType::MouseMove) {
      move(*camera, e.mouse_delta, ctx.area->main);
    }
    return Result::Running;
  };
}

static void register_orbit()
{
  OperatorType ot;
  ot.id = "view3d.orbit";
  ot.label = "Orbit View";
  ot.description = "Turn the view around its pivot (Numpad . sets the pivot)";
  ot.poll = has_camera;
  ot.exec = drag_start;
  ot.modal = drag_modal([](ViewportCamera &camera, base::vec2 d, const base::Rect &) {
    /* As if grabbing the scene: drag right → it turns right, drag down → see it from above. */
    camera.orbit(-d.x * ORBIT_SPEED, -d.y * ORBIT_SPEED);
  });
  register_operator(std::move(ot));
}

static void register_pan()
{
  OperatorType ot;
  ot.id = "view3d.pan";
  ot.label = "Pan View";
  ot.description = "Move the view up, down, left and right";
  ot.poll = has_camera;
  ot.exec = drag_start;
  ot.modal = drag_modal([](ViewportCamera &camera, base::vec2 d, const base::Rect &rect) {
    /* Metres per pixel at the pivot, so the pivot stays under the mouse. */
    const float size = 2.0f * camera.distance * std::tan(glm::radians(camera.fov_degrees) * 0.5f);
    const float per_pixel = size / std::max(rect.h, 1.0f);
    camera.pan(-d.x * per_pixel, d.y * per_pixel);
  });
  register_operator(std::move(ot));
}

static void register_zoom()
{
  OperatorType ot;
  ot.id = "view3d.zoom";
  ot.label = "Zoom View";
  ot.description = "Move toward the pivot or away from it";
  ot.poll = has_camera;
  ot.invoke = [](Context &ctx, props::Values &, const Event &e) {
    if (e.wheel.y == 0.0f) {
      return Result::Cancelled;
    }
    viewport_camera(ctx.area)->zoom(std::pow(ZOOM_STEP, -e.wheel.y)); /* wheel up = closer */
    return Result::Finished;
  };
  register_operator(std::move(ot));
}

/* A rough radius: the largest shape number (sizes and radii) times the largest scale.
 * TODO(later): exact bounds from the SDF, which would also count Boolean operands. */
static float rough_radius(const scene::Object &ob)
{
  float r = 1.0f;
  if (const auto *shape = std::get_if<scene::SdfShape>(&ob.data)) {
    r = std::max(*std::ranges::max_element(shape->params), 0.1f);
  }
  const base::vec3 s = glm::abs(ob.transform.scale);
  return r * std::max({s.x, s.y, s.z});
}

static void register_view_selected()
{
  OperatorType ot;
  ot.id = "view3d.view_selected";
  ot.label = "Frame Selected";
  ot.description = "Move the view to the selection; it becomes the pivot for orbit and zoom";
  ot.poll = [](const Context &ctx) {
    return has_camera(ctx) && !ctx.doc.scene.selection.selected.empty();
  };
  ot.exec = [](Context &ctx, props::Values &) {
    const scene::Scene &scene = ctx.scene();
    std::vector<const scene::Object *> objects;
    base::vec3 center{0.0f};
    for (const scene::ObjectId id : scene.selection.selected) {
      if (const scene::Object *ob = scene::find_object(scene, id)) {
        objects.push_back(ob);
        center += ob->transform.location;
      }
    }
    if (objects.empty()) {
      return Result::Cancelled;
    }
    center /= float(objects.size());
    float radius = 0.0f;
    for (const scene::Object *ob : objects) {
      radius = std::max(radius, glm::length(ob->transform.location - center) + rough_radius(*ob));
    }
    viewport_camera(ctx.area)->frame(center, radius);
    return Result::Finished;
  };
  register_operator(std::move(ot));
}

void register_navigate_operators()
{
  register_orbit();
  register_pan();
  register_zoom();
  register_view_selected();

  /* Blender's keys. Shift + middle first: items are tried in order. */
  Keymap &km = keymap("View3D");
  km.add_mouse(MouseButton::Middle, {.shift = true}, "view3d.pan");
  km.add_mouse(MouseButton::Middle, {}, "view3d.orbit");
  km.add_mouse(MouseButton::None, {}, "view3d.zoom").type = EventType::MouseWheel;
  /* Numpad . is Blender's key. The main . opens a pivot menu there; we have none, so it frames
   * too (handy on laptops). Listed first, so menus show "Numpad .". */
  km.add_key(Key::NumpadPeriod, {}, "view3d.view_selected");
  km.add_key(Key::Period, {}, "view3d.view_selected");
}

}  // namespace editors::view3d
