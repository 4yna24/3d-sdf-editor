#include "editors/space_view3d/space_view3d.hh"

#include <algorithm>
#include <memory>
#include <utility>
#include <vector>

#include "draw/engine.hh"
#include "editors/space_view3d/view3d_intern.hh"
#include "gpu/framebuffer.hh"
#include "scene/shape_type.hh"
#include "ui/widgets.hh"
#include "wm/editor.hh"
#include "wm/keymap.hh"
#include "wm/menu.hh"
#include "wm/operator.hh"
#include "wm/window_manager.hh"

namespace editors::view3d {

/* Each viewport has its own camera, mode and image. See ai/ui.md, "3D Viewport".
 *
 * It renders into its own image (a framebuffer), and only when something changed: a notifier
 * came (the scene or selection changed), the camera moved, or the area was resized. Otherwise
 * the old image is shown again and the GPU does no work.
 *
 * Mouse and keys are operators in the "View3D" keymap: view3d_navigate.cc (orbit, pan, zoom,
 * frame), view3d_select.cc (click to select), view3d_gizmo.cc (gizmo handles), view3d_fly.cc
 * (fly mode). G / R / S are in editors/transform/.
 *
 * The toolbar on the left picks the active tool, as Blender's (T region). The tool only decides
 * which gizmo is shown; clicking to select works with every tool. */

/* Blender's tool ids. A new tool = a line here (and its gizmo parts). */
struct Tool {
  const char *id;
  const char *label;
  int gizmo;
};
static const Tool TOOLS[] = {
    {"builtin.select", "Select", 0},
    {"builtin.move", "Move", GIZMO_MOVE},
    {"builtin.rotate", "Rotate", GIZMO_ROTATE},
    {"builtin.scale", "Scale", GIZMO_SCALE},
    {"builtin.transform", "Transform", GIZMO_MOVE | GIZMO_ROTATE | GIZMO_SCALE},
};

static const Tool *find_tool(const std::string &id)
{
  for (const Tool &t : TOOLS) {
    if (t.id == id) {
      return &t;
    }
  }
  return nullptr;
}

class View3DEditor : public wm::Editor {
 public:
  ViewportCamera camera;
  std::string tool = "builtin.select";

  int gizmo_parts() const
  {
    const Tool *t = find_tool(tool);
    return t ? t->gizmo : 0;
  }

  void draw_header(wm::Context &ctx) override
  {
    wm::draw_menu(ctx, "VIEW3D_MT_view");
    wm::draw_menu(ctx, "VIEW3D_MT_add");

    /* Mode switch on the right: one button per registered draw engine. */
    float width = 0.0f;
    for (const draw::EngineType &t : draw::engine_types()) {
      width += ui::button_width(t.label);
    }
    ui::align_right(width);
    for (const draw::EngineType &t : draw::engine_types()) {
      if (ui::toggle(t.label, t.id == engine_id_)) {
        engine_id_ = t.id;
      }
    }
  }

  void draw_main(wm::Context &ctx, wm::Rect rect) override
  {
    /* Make the engine for the chosen mode (again, when the mode changed). */
    if (!engine_ || engine_made_for_ != engine_id_) {
      const draw::EngineType *type = draw::find_engine_type(engine_id_);
      engine_ = type ? type->create() : nullptr;
      engine_made_for_ = engine_id_;
      needs_render_ = true;
    }
    if (!engine_ || !engine_->available()) {
      ui::centered_label("This viewport mode comes later");
      return;
    }

    /* The image has as many pixels as the area (2x on a HiDPI screen). */
    const float scale = ui::pixel_scale();
    const int width = std::max(1, int(rect.w * scale));
    const int height = std::max(1, int(rect.h * scale));
    if (framebuffer_.resize(width, height)) {
      needs_render_ = true;
    }
    if (camera != rendered_camera_) {
      needs_render_ = true;
    }

    if (needs_render_) {
      engine_->sync(ctx.scene());
      draw::View view;
      view.view = camera.view_matrix();
      view.projection = camera.projection(float(width) / float(height));
      view.width = width;
      view.height = height;
      view.camera_position = camera.position;
      engine_->draw(view, framebuffer_);
      rendered_camera_ = camera;
      needs_render_ = false;
    }
    ui::image(framebuffer_.color(), rect);
    draw_gizmo(ctx.scene(), camera, rect, gizmo_parts());
    draw_toolbar(ctx, rect);
  }

  void draw_toolbar(wm::Context &ctx, wm::Rect rect)
  {
    std::vector<std::string> labels;
    int active = 0;
    for (const Tool &t : TOOLS) {
      if (t.id == tool) {
        active = int(labels.size());
      }
      labels.emplace_back(t.label);
    }
    const int clicked = ui::toolbar({rect.x + 6.0f, rect.y + 6.0f}, labels, active);
    if (clicked >= 0) {
      props::Values args;
      args.set("name", std::string(TOOLS[clicked].id));
      ctx.wm.run_operator("wm.tool_set_by_id", std::move(args));
    }
  }

  bool on_notify(const wm::Notifier &) override
  {
    needs_render_ = true; /* Scene, selection or layout changed: make a new image. */
    return true;
  }

  base::json save_state() const override
  {
    return {{"engine", engine_id_}, {"camera", camera.save()}, {"tool", tool}};
  }

  void load_state(const base::json &state) override
  {
    engine_id_ = state.value("engine", engine_id_);
    tool = state.value("tool", tool);
    if (const auto it = state.find("camera"); it != state.end()) {
      camera.load(*it);
    }
  }

 private:
  std::string engine_id_ = "RAYMARCH";
  std::string engine_made_for_;
  std::unique_ptr<draw::Engine> engine_;
  gpu::Framebuffer framebuffer_;
  ViewportCamera rendered_camera_; /* The camera of the image we have. Different → render. */
  bool needs_render_ = true;
};

/* Add ▸ SDF ▸ (every registered shape), Add ▸ Light ▸ (Point, Sun).
 * Built from the shape registry, so a new shape file shows up here by itself. */
static void register_add_menus()
{
  std::vector<wm::MenuItem> shapes;
  int last_group = -1;
  for (const scene::ShapeType &type : scene::shape_types().all()) {
    if (last_group != -1 && type.menu_group != last_group) {
      shapes.emplace_back("-");
    }
    last_group = type.menu_group;
    props::Values args;
    args.set("shape", type.id);
    shapes.emplace_back("object.shape_add", std::move(args), type.label);
  }
  wm::register_menu({"VIEW3D_MT_shape_add", "SDF", std::move(shapes)});

  std::vector<wm::MenuItem> lights;
  for (const auto &[type, label] : {std::pair{"POINT", "Point"}, std::pair{"SUN", "Sun"}}) {
    props::Values args;
    args.set("type", std::string(type));
    lights.emplace_back("object.light_add", std::move(args), label);
  }
  wm::register_menu({"VIEW3D_MT_light_add", "Light", std::move(lights)});

  wm::register_menu(
      {"VIEW3D_MT_add", "Add", {"menu:VIEW3D_MT_shape_add", "menu:VIEW3D_MT_light_add"}});

  /* Shift+A: the same menu at the mouse. */
  wm::keymap("View3D")
      .add_key(platform::Key::A, {.shift = true}, "wm.call_menu")
      .args.set("name", std::string("VIEW3D_MT_add"));
}

static View3DEditor *viewport_editor(wm::Area *area)
{
  if (!area || area->editor_type != "VIEW_3D") {
    return nullptr;
  }
  return dynamic_cast<View3DEditor *>(area->editor.get());
}

ViewportCamera *viewport_camera(wm::Area *area)
{
  View3DEditor *editor = viewport_editor(area);
  return editor ? &editor->camera : nullptr;
}

int viewport_gizmo_parts(wm::Area *area)
{
  View3DEditor *editor = viewport_editor(area);
  return editor ? editor->gizmo_parts() : 0;
}

/* Blender's name. Run by the toolbar buttons; a hotkey can run it too. */
static void register_tool_set()
{
  wm::OperatorType ot;
  ot.id = "wm.tool_set_by_id";
  ot.label = "Set Tool";
  ot.description = "Make a tool the active one in this viewport";
  ot.args.add_string("name", "Tool", "builtin.select");
  ot.poll = [](const wm::Context &ctx) { return viewport_editor(ctx.area) != nullptr; };
  ot.exec = [](wm::Context &ctx, props::Values &args) {
    const Tool *t = find_tool(args.get<std::string>("name"));
    if (!t) {
      return wm::Result::Cancelled;
    }
    viewport_editor(ctx.area)->tool = t->id;
    ctx.notify({wm::Category::Screen});
    return wm::Result::Finished;
  };
  wm::register_operator(std::move(ot));
}

void register_type()
{
  wm::register_editor_type({
      .id = "VIEW_3D",
      .label = "3D Viewport",
      .icon = "3D",
      .keymap = "View3D",
      .create = [] { return std::make_unique<View3DEditor>(); },
  });

  register_tool_set();
  register_fly_operator();
  register_navigate_operators();
  register_gizmo_operator(); /* Before select: a press on a handle must not select. */
  register_select_operator();

  /* Items are operator ids, so a hotkey in the "View3D" keymap shows up here too. */
  wm::register_menu({"VIEW3D_MT_view", "View", {"view3d.view_selected", "-", "view3d.fly"}});
  register_add_menus();
}

}  // namespace editors::view3d
