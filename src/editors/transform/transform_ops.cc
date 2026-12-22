/* Move, rotate and scale the selected objects: Blender's transform.translate, transform.rotate
 * and transform.resize.
 *
 *   G / R / S           start in the view: the mouse moves, turns or scales in the screen plane
 *   a gizmo handle      start along one global axis (the gizmo sets "constraint")
 *   mouse move          updates live
 *   left click, Enter   confirm. Started by dragging a gizmo: releasing the button confirms.
 *   right click, Esc    cancel: everything goes back to where it was
 *
 * Confirmed = one undo step, and the values show in the Adjust Last Operation panel (bottom left).
 * Changing them there runs exec() again on the state before (wm: repeat_last), still one step.
 *
 * invoke() and modal() only turn the mouse into args (value, or angle + axis). exec() and the
 * live update both apply those args the same way, so the panel gives exactly what the mouse did. */

#include "editors/transform/transform_ops.hh"

#include <cmath>
#include <vector>

#include "editors/space_view3d/space_view3d.hh"
#include "scene/scene.hh"
#include "ui/widgets.hh"
#include "wm/keymap.hh"
#include "wm/operator.hh"

namespace editors::transform {

using namespace wm;
using view3d::ViewportCamera;

enum class Mode { Translate, Rotate, Resize };

struct Original {
  scene::ObjectId id;
  scene::Transform transform;
};

/* What a running transform remembers between events. Only one modal operator runs at a time,
 * so one is enough (Blender keeps this in op->customdata). */
struct Running {
  std::vector<Original> objects;
  base::vec3 center{0.0f};
  ViewportCamera camera; /* As it was at the start. */
  base::Rect rect;       /* The viewport, window units. */
  base::vec2 mouse_start{0.0f};
  base::vec2 center_screen{0.0f};
  float last_angle = 0.0f; /* Rotate: the mouse angle last time, and the total so far, so */
  float angle = 0.0f;      /* turning more than half a circle works. */
};
static Running g_running;

static std::vector<Original> selected_objects(const scene::Scene &scene)
{
  std::vector<Original> out;
  for (const scene::ObjectId id : scene.selection.selected) {
    if (const scene::Object *ob = scene::find_object(scene, id)) {
      out.push_back({id, ob->transform});
    }
  }
  return out;
}

/* Rotate and scale happen around the middle of the selection (Blender's "Median Point"). */
static base::vec3 median(const std::vector<Original> &objects)
{
  base::vec3 sum{0.0f};
  for (const Original &o : objects) {
    sum += o.transform.location;
  }
  return objects.empty() ? sum : sum / float(objects.size());
}

static base::vec3 axis_vector(int axis)
{
  base::vec3 a{0.0f};
  a[axis] = 1.0f;
  return a;
}

/* Euler XYZ angles (as scene::matrix() uses them) → rotation matrix, and back. */
static base::mat3 euler_to_matrix(base::vec3 r)
{
  base::mat4 m = glm::rotate(base::mat4(1.0f), r.z, base::vec3(0, 0, 1));
  m = glm::rotate(m, r.y, base::vec3(0, 1, 0));
  m = glm::rotate(m, r.x, base::vec3(1, 0, 0));
  return base::mat3(m);
}

static base::vec3 matrix_to_euler(const base::mat3 &m)
{
  /* m = Rz * Ry * Rx. glm stores columns: m[column][row]. */
  const float y = std::asin(glm::clamp(-m[0][2], -1.0f, 1.0f));
  return {std::atan2(m[1][2], m[2][2]), y, std::atan2(m[0][1], m[0][0])};
}

/* Set every object to its original transform changed by the args. */
static void apply(scene::Scene &scene,
                  Mode mode,
                  const std::vector<Original> &objects,
                  const props::Values &args)
{
  const base::vec3 center = median(objects);
  for (const Original &o : objects) {
    scene::Transform t = o.transform;
    switch (mode) {
      case Mode::Translate:
        t.location += args.get<base::vec3>("value");
        break;
      case Mode::Rotate: {
        const base::vec3 axis = args.get<base::vec3>("axis", {0.0f, 0.0f, 1.0f});
        if (glm::length(axis) < 1e-6f) {
          break;
        }
        const base::mat3 r(
            glm::rotate(base::mat4(1.0f), args.get<float>("angle"), glm::normalize(axis)));
        t.location = center + r * (t.location - center);
        t.rotation = matrix_to_euler(r * euler_to_matrix(t.rotation));
        break;
      }
      case Mode::Resize: {
        /* Per axis on the object's own scale, so a turned object never gets sheared. */
        const base::vec3 s = args.get<base::vec3>("value", base::vec3(1.0f));
        t.location = center + s * (t.location - center);
        t.scale *= s;
        break;
      }
    }
    scene::set_transform(scene, o.id, t);
  }
}

static float screen_angle(base::vec2 v)
{
  return std::atan2(v.y, v.x);
}

/* The mouse at `mouse` → the args. */
static void update_args(Mode mode, props::Values &args, base::vec2 mouse)
{
  Running &r = g_running;
  const ViewportCamera &camera = r.camera;
  const int axis = args.get<int>("constraint", -1);
  /* The axis on screen: pixels per metre along it. */
  base::vec2 axis_screen{0.0f};
  base::vec2 tip;
  if (axis >= 0 && camera.to_screen(r.center + axis_vector(axis), r.rect, tip)) {
    axis_screen = tip - r.center_screen;
  }
  const float axis_len2 = glm::dot(axis_screen, axis_screen);

  switch (mode) {
    case Mode::Translate: {
      const base::vec2 d = mouse - r.mouse_start;
      base::vec3 value{0.0f};
      if (axis < 0) { /* In the screen plane, so the object stays under the mouse. */
        const float px = camera.pixel_size(r.center, r.rect);
        value = camera.right() * (d.x * px) - camera.up() * (d.y * px);
      }
      else if (axis_len2 > 1e-6f) { /* Along the axis: the part of the mouse move along it. */
        value = axis_vector(axis) * (glm::dot(d, axis_screen) / axis_len2);
      }
      args.set("value", value);
      break;
    }
    case Mode::Rotate: {
      /* The mouse turning around the centre on screen. Screen y points down, so the angle grows
       * clockwise, as a positive turn around `forward` looks from the camera. */
      const float a = screen_angle(mouse - r.center_screen);
      r.angle += std::remainder(a - r.last_angle, 2.0f * float(M_PI));
      r.last_angle = a;
      const base::vec3 rot_axis = axis < 0 ? camera.forward() : axis_vector(axis);
      const float sign = glm::dot(rot_axis, camera.forward()) < 0.0f ? -1.0f : 1.0f;
      args.set("angle", r.angle * sign);
      args.set("axis", rot_axis);
      break;
    }
    case Mode::Resize: {
      const base::vec2 from = r.mouse_start - r.center_screen;
      const base::vec2 to = mouse - r.center_screen;
      base::vec3 value{1.0f};
      if (axis < 0) { /* Distance to the centre, compared to where the mouse started. */
        value = base::vec3(glm::length(to) / std::max(glm::length(from), 1.0f));
      }
      else if (axis_len2 > 1e-6f) {
        const base::vec2 dir = axis_screen / std::sqrt(axis_len2);
        const float start = glm::dot(from, dir);
        value[axis] = std::abs(start) > 1.0f ? std::max(glm::dot(to, dir) / start, 0.0f) : 1.0f;
      }
      args.set("value", value);
      break;
    }
  }
}

static Result changed(Context &ctx)
{
  ctx.doc.modified = true;
  ctx.notify({Category::Object, Action::Changed});
  return Result::Finished;
}

static Result cancel(Context &ctx)
{
  for (const Original &o : g_running.objects) {
    scene::set_transform(ctx.scene(), o.id, o.transform);
  }
  ctx.notify({Category::Object, Action::Changed});
  return Result::Cancelled;
}

static Result transform_exec(Mode mode, Context &ctx, props::Values &args)
{
  const std::vector<Original> objects = selected_objects(ctx.scene());
  if (objects.empty()) {
    return Result::Cancelled;
  }
  apply(ctx.scene(), mode, objects, args);
  return changed(ctx);
}

static Result transform_invoke(Mode mode, Context &ctx, props::Values &args, const Event &e)
{
  const ViewportCamera *camera = view3d::viewport_camera(ctx.area);
  std::vector<Original> objects = selected_objects(ctx.scene());
  if (!camera || objects.empty()) {
    return Result::Cancelled;
  }
  Running &r = g_running;
  r = {};
  r.center = median(objects);
  r.objects = std::move(objects);
  r.camera = *camera;
  r.rect = ctx.area->main;
  /* A key event has no mouse position of its own. */
  r.mouse_start = platform::is_mouse_event(e) ? e.mouse : ui::mouse_position();
  if (!camera->to_screen(r.center, r.rect, r.center_screen)) {
    r.center_screen = {r.rect.x + r.rect.w * 0.5f, r.rect.y + r.rect.h * 0.5f};
  }
  r.last_angle = screen_angle(r.mouse_start - r.center_screen);
  update_args(mode, args, r.mouse_start); /* Nothing moved yet: fills the args with "no change". */
  return Result::Running;
}

static Result transform_modal(Mode mode, Context &ctx, props::Values &args, const Event &e)
{
  const bool release_confirm = args.get<bool>("release_confirm");
  switch (e.type) {
    case EventType::MouseMove:
      update_args(mode, args, e.mouse);
      apply(ctx.scene(), mode, g_running.objects, args);
      ctx.notify({Category::Object, Action::Changed});
      return Result::Running;
    case EventType::MouseDown:
      if (e.button == MouseButton::Right) {
        return cancel(ctx);
      }
      if (e.button == MouseButton::Left && !release_confirm) {
        return changed(ctx);
      }
      return Result::Running;
    case EventType::MouseUp:
      if (e.button == MouseButton::Left && release_confirm) {
        return changed(ctx);
      }
      return Result::Running;
    case EventType::KeyDown:
      if (e.key == Key::Escape) {
        return cancel(ctx);
      }
      if (e.key == Key::Enter) {
        return changed(ctx);
      }
      return Result::Running;
    default:
      return Result::Running;
  }
}

static void register_mode(Mode mode, OperatorType ot)
{
  ot.undo = true;
  ot.redo = true;
  /* Set by whoever starts it (the gizmo); not shown in the Adjust Last Operation panel. */
  const auto hidden = [](const void *) { return false; };
  ot.args.add_int("constraint", "Constraint Axis", -1).set_visible(hidden); /* -1 = view, 0..2 = X, Y, Z */
  ot.args.add_bool("release_confirm", "Confirm on Release", false).set_visible(hidden);
  ot.poll = [](const Context &ctx) { return !ctx.doc.scene.selection.selected.empty(); };
  ot.exec = [mode](Context &ctx, props::Values &args) { return transform_exec(mode, ctx, args); };
  ot.invoke = [mode](Context &ctx, props::Values &args, const Event &e) {
    return transform_invoke(mode, ctx, args, e);
  };
  ot.modal = [mode](Context &ctx, props::Values &args, const Event &e) {
    return transform_modal(mode, ctx, args, e);
  };
  register_operator(std::move(ot));
}

void register_operators()
{
  {
    OperatorType ot;
    ot.id = "transform.translate";
    ot.label = "Move";
    ot.description = "Move the selected objects";
    ot.args.add_vec3("value", "Move", base::vec3(0.0f)).set_unit(props::Unit::Length);
    register_mode(Mode::Translate, std::move(ot));
  }
  {
    OperatorType ot;
    ot.id = "transform.rotate";
    ot.label = "Rotate";
    ot.description = "Rotate the selected objects around their middle";
    ot.args.add_float("angle", "Angle", 0.0f).set_unit(props::Unit::Angle);
    ot.args.add_vec3("axis", "Axis", {0.0f, 0.0f, 1.0f}).range(-1.0f, 1.0f);
    register_mode(Mode::Rotate, std::move(ot));
  }
  {
    OperatorType ot;
    ot.id = "transform.resize";
    ot.label = "Scale";
    ot.description = "Scale the selected objects around their middle";
    ot.args.add_vec3("value", "Scale", base::vec3(1.0f)).range(0.0f, 1000.0f);
    register_mode(Mode::Resize, std::move(ot));
  }

  /* Blender's keys: in the view, following the mouse. */
  Keymap &km = keymap("View3D");
  km.add_key(Key::G, {}, "transform.translate");
  km.add_key(Key::R, {}, "transform.rotate");
  km.add_key(Key::S, {}, "transform.resize");
}

}  // namespace editors::transform
