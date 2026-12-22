/* The transform gizmo of the Move, Rotate, Scale and Transform tools, as in Blender:
 *
 *   Move       an arrow along each global axis
 *   Rotate     a ring around each global axis
 *   Scale      short lines ending in small squares ("cubes")
 *   Transform  all three: scale inside, arrows outside, rings around
 *
 * X red, Y green, Z blue. Placed at the middle of the selection, always the same size on screen.
 * Drawn with ui::draw_* on top of the viewport image (no depth: always visible, as in Blender).
 *
 * Press on a handle and drag: "view3d.gizmo" starts the transform operator along that axis;
 * releasing confirms, right click cancels. A press anywhere else goes on to "view3d.select", so
 * clicking selects with every tool. */

#include <algorithm>
#include <cmath>

#include "editors/space_view3d/view3d_intern.hh"
#include "editors/transform/transform_ops.hh"
#include "scene/scene.hh"
#include "ui/widgets.hh"
#include "wm/keymap.hh"
#include "wm/operator.hh"
#include "wm/window_manager.hh"

namespace editors::view3d {

using namespace wm;

static constexpr float SIZE = 80.0f;      /* Length of an arrow, in pixels. */
static constexpr float HIT_DISTANCE = 7.0f; /* How close the mouse must be to a handle, pixels. */
static constexpr int RING_SEGMENTS = 48;

/* Blender's axis colors. */
static const base::vec4 AXIS_COLOR[3] = {
    {1.0f, 0.2f, 0.32f, 1.0f}, {0.55f, 0.86f, 0.0f, 1.0f}, {0.16f, 0.56f, 1.0f, 1.0f}};

struct Handle {
  enum class Tip { None, Arrow, Cube };
  const char *op = nullptr; /* The transform operator it starts. */
  int axis = 0;
  std::vector<base::vec2> line; /* On screen. */
  bool closed = false;          /* A ring. */
  Tip tip = Tip::None;
};

static std::vector<Handle> gizmo_handles(const scene::Scene &scene,
                                         const ViewportCamera &camera,
                                         const base::Rect &rect,
                                         int parts)
{
  base::vec3 center{0.0f};
  int count = 0;
  for (const scene::ObjectId id : scene.selection.selected) {
    if (const scene::Object *ob = scene::find_object(scene, id)) {
      center += ob->transform.location;
      count++;
    }
  }
  base::vec2 c;
  if (parts == 0 || count == 0 || !camera.to_screen(center /= float(count), rect, c)) {
    return {};
  }
  const float len = SIZE * camera.pixel_size(center, rect);
  const bool all = parts == (GIZMO_MOVE | GIZMO_ROTATE | GIZMO_SCALE);

  /* World points → a screen line. Empty when a point is behind the camera. */
  const auto project = [&](const std::vector<base::vec3> &points) {
    std::vector<base::vec2> out;
    for (const base::vec3 &p : points) {
      base::vec2 s;
      if (!camera.to_screen(p, rect, s)) {
        return std::vector<base::vec2>{};
      }
      out.push_back(s);
    }
    return out;
  };

  std::vector<Handle> out;
  for (int axis = 0; axis < 3; axis++) {
    base::vec3 a{0.0f};
    a[axis] = len;
    if (parts & GIZMO_SCALE) {
      const float end = all ? 0.5f : 0.85f;
      out.push_back({"transform.resize", axis, project({center + a * 0.15f, center + a * end}),
                     false, Handle::Tip::Cube});
    }
    if (parts & GIZMO_MOVE) {
      const float start = all ? 0.62f : 0.15f;
      out.push_back({"transform.translate", axis, project({center + a * start, center + a}),
                     false, Handle::Tip::Arrow});
    }
    if (parts & GIZMO_ROTATE) {
      /* A circle in the plane of the two other axes. */
      base::vec3 u{0.0f}, v{0.0f};
      u[(axis + 1) % 3] = 1.0f;
      v[(axis + 2) % 3] = 1.0f;
      const float radius = len * (all ? 1.2f : 0.9f);
      std::vector<base::vec3> ring;
      for (int i = 0; i < RING_SEGMENTS; i++) {
        const float t = 2.0f * float(M_PI) * float(i) / RING_SEGMENTS;
        ring.push_back(center + (u * std::cos(t) + v * std::sin(t)) * radius);
      }
      out.push_back({"transform.rotate", axis, project(ring), true, Handle::Tip::None});
    }
  }
  std::erase_if(out, [](const Handle &h) { return h.line.size() < 2; });
  return out;
}

static float distance_to_segment(base::vec2 p, base::vec2 a, base::vec2 b)
{
  const base::vec2 ab = b - a;
  const float len2 = glm::dot(ab, ab);
  const float t = len2 > 0.0f ? glm::clamp(glm::dot(p - a, ab) / len2, 0.0f, 1.0f) : 0.0f;
  return glm::length(p - (a + ab * t));
}

/* The handle under `mouse`, or -1. */
static int handle_at(const std::vector<Handle> &handles, base::vec2 mouse)
{
  int best = -1;
  float best_distance = HIT_DISTANCE;
  for (int i = 0; i < int(handles.size()); i++) {
    const std::vector<base::vec2> &line = handles[i].line;
    const size_t segments = handles[i].closed ? line.size() : line.size() - 1;
    for (size_t s = 0; s < segments; s++) {
      const float d = distance_to_segment(mouse, line[s], line[(s + 1) % line.size()]);
      if (d < best_distance) {
        best_distance = d;
        best = i;
      }
    }
  }
  return best;
}

static void draw_handle(const Handle &h, bool hovered)
{
  const base::vec4 color = hovered ? glm::mix(AXIS_COLOR[h.axis], base::vec4(1.0f), 0.45f)
                                   : AXIS_COLOR[h.axis];
  ui::draw_polyline(h.line, color, hovered ? 3.0f : 2.0f, h.closed);
  const base::vec2 end = h.line.back();
  const base::vec2 along = end - h.line[h.line.size() - 2];
  const base::vec2 dir = glm::length(along) > 1e-3f ? glm::normalize(along) : base::vec2(1, 0);
  const base::vec2 side{-dir.y, dir.x};
  if (h.tip == Handle::Tip::Arrow) {
    ui::draw_convex({end + dir * 12.0f, end + side * 5.0f, end - side * 5.0f}, color);
  }
  else if (h.tip == Handle::Tip::Cube) {
    const float s = 4.5f;
    ui::draw_convex({end + base::vec2(-s, -s), end + base::vec2(s, -s), end + base::vec2(s, s),
                     end + base::vec2(-s, s)},
                    color);
  }
}

/* The axis a running transform is locked to: a long thin line in the axis color, as Blender. */
static void draw_constraint_line(const ViewportCamera &camera, const base::Rect &rect)
{
  base::vec3 point, dir;
  int axis = 0;
  if (!transform::constraint_line(point, dir, axis)) {
    return;
  }
  /* As long as possible while both ends stay in front of the camera. */
  base::vec2 a, b;
  for (float len = 1000.0f; len > 0.01f; len *= 0.5f) {
    if (camera.to_screen(point - dir * len, rect, a) && camera.to_screen(point + dir * len, rect, b)) {
      ui::draw_polyline({a, b}, AXIS_COLOR[axis], 1.5f);
      return;
    }
  }
}

void draw_gizmo(const scene::Scene &scene,
                const ViewportCamera &camera,
                const base::Rect &rect,
                int parts)
{
  draw_constraint_line(camera, rect);
  const std::vector<Handle> handles = gizmo_handles(scene, camera, rect, parts);
  const int hovered = handle_at(handles, ui::mouse_position());
  for (int i = 0; i < int(handles.size()); i++) {
    draw_handle(handles[i], i == hovered);
  }
}

void register_gizmo_operator()
{
  OperatorType ot;
  ot.id = "view3d.gizmo";
  ot.label = "Use Gizmo";
  ot.description = "Drag a gizmo handle to move, rotate or scale along that axis";
  ot.poll = [](const Context &ctx) { return viewport_gizmo_parts(ctx.area) != 0; };
  ot.invoke = [](Context &ctx, props::Values &, const Event &e) {
    const std::vector<Handle> handles = gizmo_handles(
        ctx.scene(), *viewport_camera(ctx.area), ctx.area->main, viewport_gizmo_parts(ctx.area));
    const int i = handle_at(handles, e.mouse);
    if (i < 0) {
      return Result::PassThrough; /* Not on a handle: the click selects. */
    }
    props::Values args;
    args.set("constraint", handles[i].axis);
    args.set("release_confirm", true);
    const Result r = ctx.wm.invoke_operator(handles[i].op, ctx, std::move(args), e);
    return r == Result::Running ? Result::Finished : r; /* The transform runs on, modal. */
  };
  register_operator(std::move(ot));

  /* Must come before "view3d.select" in the keymap: items are tried in order. */
  keymap("View3D").add_mouse(MouseButton::Left, {}, "view3d.gizmo");
}

}  // namespace editors::view3d
