#include "editors/space_properties/space_properties.hh"

#include <variant>
#include <vector>

#include "scene/scene_props.hh"
#include "scene/shape_type.hh"
#include "ui/widgets.hh"
#include "wm/editor.hh"
#include "wm/window_manager.hh"

namespace editors::properties {

/* ------------------------------------------------------------------------------------------ */
/* Tab registry. */

static std::vector<Tab> &tabs()
{
  static std::vector<Tab> list;
  return list;
}

void register_tab(Tab tab)
{
  tabs().push_back(std::move(tab));
}

static bool tab_shown(const Tab &tab, wm::Context &ctx)
{
  return !tab.poll || tab.poll(ctx);
}

/* ------------------------------------------------------------------------------------------ */
/* Drawing helpers for tabs. */

/** Every property of the struct at `path`, each with the widget its description asks for.
 * A change does not touch the data here: it runs "props.set" with the same path. */
static void draw_struct(wm::Context &ctx, const std::string &path)
{
  const props::Ref ref = scene::resolve(ctx.scene(), path);
  if (!ref) {
    return;
  }
  for (const props::PropertyDesc &desc : ref.desc->props) {
    props::Value value = desc.get(ref.data);
    if (ui::property(desc, value)) {
      props::Values args;
      args.set("path", path + "/" + desc.id);
      args.set("value", value);
      ctx.wm.run_operator("props.set", std::move(args));
    }
  }
}

static void draw_placeholder(wm::Context &)
{
  ui::label_dim("Comes later.");
}

/* Polls by object type. Every object has the Object tab; the rest depends on the type,
 * as Blender shows Mesh, Light or Camera data tabs. */
template<class T> static bool active_is(wm::Context &ctx)
{
  const scene::Object *ob = ctx.active_object();
  return ob && std::holds_alternative<T>(ob->data);
}

static bool has_active(wm::Context &ctx)
{
  return ctx.active_object() != nullptr;
}

static void draw_object_tab(wm::Context &ctx)
{
  const scene::Object &ob = *ctx.active_object();
  ui::label(ob.name);
  if (ui::panel("Transform")) {
    draw_struct(ctx, scene::object_path(ob.id) + "/transform");
  }
}

/* The shape's own numbers. Which ones (Radius, or Size X/Y/Z) comes from its shape type. */
static void draw_shape_tab(wm::Context &ctx)
{
  const scene::Object &ob = *ctx.active_object();
  const auto &shape = std::get<scene::SdfShape>(ob.data);
  const scene::ShapeType *type = scene::shape_types().find(shape.type);
  ui::label(ob.name);
  if (ui::panel(type ? type->label : shape.type)) {
    draw_struct(ctx, scene::object_path(ob.id) + "/shape");
  }
}

/* Blender's order: scene-wide settings, then the collection, then the active object's tabs. */
static void register_builtin_tabs()
{
  enum { SCENE_GROUP, COLLECTION_GROUP, OBJECT_GROUP };

  /* TODO(later): render settings, output size and file, view layers, scene units, world. */
  register_tab({"RENDER", "Render", "RN", SCENE_GROUP, {}, draw_placeholder});
  register_tab({"OUTPUT", "Output", "OU", SCENE_GROUP, {}, draw_placeholder});
  register_tab({"VIEW_LAYER", "View Layer", "VL", SCENE_GROUP, {}, draw_placeholder});
  register_tab({"SCENE", "Scene", "SC", SCENE_GROUP, {}, draw_placeholder});
  register_tab({"WORLD", "World", "WO", SCENE_GROUP, {}, draw_placeholder});

  /* TODO(roadmap 4): the active collection's name and visibility. */
  register_tab({"COLLECTION", "Collection", "CO", COLLECTION_GROUP, {}, draw_placeholder});

  register_tab({"OBJECT", "Object", "OB", OBJECT_GROUP, has_active, draw_object_tab});
  /* TODO(later): modifiers (twist, bend, round, ... SDFs make these easy). */
  register_tab(
      {"MODIFIERS", "Modifiers", "MD", OBJECT_GROUP, active_is<scene::SdfShape>, draw_placeholder});
  /* The object data tab: one per object type. TODO(roadmap 4): light, camera. */
  register_tab({"SHAPE", "Shape", "SH", OBJECT_GROUP, active_is<scene::SdfShape>, draw_shape_tab});
  register_tab({"LIGHT", "Light", "LI", OBJECT_GROUP, active_is<scene::Light>, draw_placeholder});
  register_tab({"CAMERA", "Camera", "CA", OBJECT_GROUP, active_is<scene::Camera>, draw_placeholder});
  /* TODO(roadmap 4): color. */
  register_tab(
      {"MATERIAL", "Material", "MA", OBJECT_GROUP, active_is<scene::SdfShape>, draw_placeholder});
}

/* ------------------------------------------------------------------------------------------ */
/* The editor. */

class PropertiesEditor : public wm::Editor {
 public:
  void draw_main(wm::Context &ctx, wm::Rect) override
  {
    const Tab *current = current_tab(ctx);

    /* Tab column on the left. */
    const float width = ui::button_width("MM");
    ui::begin_column("##tabs", width);
    int last_group = -1;
    for (const Tab &tab : tabs()) {
      if (!tab_shown(tab, ctx)) {
        continue;
      }
      if (last_group != -1 && tab.group != last_group) {
        ui::spacing();
      }
      last_group = tab.group;
      if (ui::toggle(tab.icon, &tab == current, width)) {
        chosen_ = tab.id;
      }
      ui::tooltip(tab.label);
    }
    ui::end_column();

    /* The tab's contents. */
    ui::same_line();
    ui::begin_column("##content", 0.0f);
    if (current) {
      ui::label_dim(current->label);
      current->draw(ctx);
    }
    ui::end_column();
  }

  base::json save_state() const override
  {
    return {{"tab", chosen_}};
  }

  void load_state(const base::json &state) override
  {
    chosen_ = state.value("tab", chosen_);
  }

 private:
  /* The tab the user picked. Kept even while it is hidden: pick a light (no Shape tab), then a
   * sphere again, and the Shape tab comes back. */
  std::string chosen_ = "OBJECT";

  const Tab *current_tab(wm::Context &ctx) const
  {
    const Tab *first = nullptr;
    for (const Tab &tab : tabs()) {
      if (!tab_shown(tab, ctx)) {
        continue;
      }
      if (tab.id == chosen_) {
        return &tab;
      }
      if (!first) {
        first = &tab;
      }
    }
    return first;
  }
};

void register_type()
{
  wm::register_editor_type({
      .id = "PROPERTIES",
      .label = "Properties",
      .icon = "PR",
      .keymap = "Properties",
      .create = [] { return std::make_unique<PropertiesEditor>(); },
  });
  register_builtin_tabs();
}

}  // namespace editors::properties
