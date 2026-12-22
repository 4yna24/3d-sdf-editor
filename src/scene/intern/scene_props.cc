#include "scene/scene_props.hh"

#include <charconv>

#include "scene/intern/scene_intern.hh"
#include "scene/modifier_type.hh"
#include "scene/shape_type.hh"

namespace scene {

const props::StructDesc &transform_desc()
{
  static const props::StructDesc desc = [] {
    using props::Type;
    using props::Unit;
    props::StructDesc d;
    d.add_member(&Transform::location, "location", "Location", Type::Vec3)
        .set_unit(Unit::Length);
    d.add_member(&Transform::rotation, "rotation", "Rotation", Type::Vec3)
        .set_unit(Unit::Angle);
    /* Not 0: a zero scale has no inverse matrix. Negative (mirroring) can come later. */
    d.add_member(&Transform::scale, "scale", "Scale", Type::Vec3).range(0.001f, 1000.0f);
    return d;
  }();
  return desc;
}

const props::StructDesc &object_desc()
{
  static const props::StructDesc desc = [] {
    props::StructDesc d;
    /* Hidden objects are not drawn and cannot be clicked, but a Boolean still uses them,
     * as Blender's eye icon (hide in viewport) does. */
    d.add_member(&Object::visible, "visible", "Visible", props::Type::Bool)
        .set_tooltip("Show in the viewport. A Boolean modifier uses the object either way");
    return d;
  }();
  return desc;
}

std::string object_path(ObjectId id)
{
  return "objects/" + std::to_string(id);
}

/* Cut the text before the first '/' off `path` and return it. */
static std::string_view take_part(std::string_view &path)
{
  const size_t slash = path.find('/');
  const std::string_view part = path.substr(0, slash);
  path = slash == std::string_view::npos ? std::string_view{} : path.substr(slash + 1);
  return part;
}

static bool parse_index(std::string_view text, size_t &out)
{
  const auto [end, err] = std::from_chars(text.data(), text.data() + text.size(), out);
  return err == std::errc{} && end == text.data() + text.size() && !text.empty();
}

/* "modifiers/<i>" → the modifier, and `rest` = what comes after the index. */
static Modifier *resolve_modifier(Object &ob, std::string_view path, std::string_view &rest)
{
  rest = path;
  if (take_part(rest) != "modifiers") {
    return nullptr;
  }
  size_t i = 0;
  if (!parse_index(take_part(rest), i) || i >= ob.modifiers.size()) {
    return nullptr;
  }
  return &ob.modifiers[i];
}

/* "objects/<id>/..." → the object, and `rest` = what comes after the id. */
static Object *resolve_object(Scene &scene, std::string_view path, std::string_view &rest)
{
  rest = path;
  if (take_part(rest) != "objects") {
    return nullptr;
  }
  const std::string_view id_text = take_part(rest);
  ObjectId id = base::NO_ID;
  const auto [end, err] = std::from_chars(id_text.data(), id_text.data() + id_text.size(), id);
  if (err != std::errc{} || end != id_text.data() + id_text.size()) {
    return nullptr;
  }
  return find_object(scene, id);
}

props::Ref resolve(Scene &scene, std::string_view path)
{
  std::string_view rest;
  Object *ob = resolve_object(scene, path, rest);
  if (!ob) {
    return {};
  }
  if (rest.empty()) {
    return {&object_desc(), ob};
  }
  if (rest == "transform") {
    /* Always the same list, and the values are named fields of Transform. */
    return {&transform_desc(), &ob->transform};
  }
  if (rest == "shape") {
    /* The list depends on the object: its shape type says what params[0], [1], ... mean.
     * Not a shape (a light, a camera) → no Ref. */
    SdfShape *shape = std::get_if<SdfShape>(&ob->data);
    const ShapeType *type = shape ? shape_types().find(shape->type) : nullptr;
    if (!type) {
      return {};
    }
    return {&type->params, shape->params.data()};
  }
  std::string_view after;
  if (Modifier *m = resolve_modifier(*ob, rest, after)) {
    if (after.empty()) {
      return {&modifier_desc(), m}; /* name, show_viewport, show_expanded */
    }
    const ModifierType *type = modifier_types().find(m->type);
    if (after == "settings" && type) {
      return {&type->settings, modifier_settings(*m)};
    }
    return {};
  }
  /* TODO(roadmap 4): "light", "camera", "material". */
  return {};
}

std::string modifier_path(ObjectId id, size_t index)
{
  return object_path(id) + "/modifiers/" + std::to_string(index);
}

ObjectId set_property(Scene &scene, std::string_view path, const props::Value &value)
{
  const size_t slash = path.rfind('/');
  if (slash == std::string_view::npos) {
    return base::NO_ID;
  }
  const props::Ref ref = resolve(scene, path.substr(0, slash));
  if (!ref) {
    return base::NO_ID;
  }
  const props::PropertyDesc *desc = ref.desc->find(std::string(path.substr(slash + 1)));
  if (!desc || !desc->set) {
    return base::NO_ID;
  }
  /* resolve() already checked the path, so this finds the object. */
  std::string_view rest;
  Object *ob = resolve_object(scene, path, rest);

  if (ref.desc == &modifier_desc() && desc->id == "name") {
    /* Names are unique among the object's modifiers, as Blender's name setter makes them. */
    const std::string *text = std::get_if<std::string>(&value);
    Modifier *m = static_cast<Modifier *>(ref.data);
    const std::string clean = text ? trimmed(*text) : std::string();
    if (clean.empty() || clean == m->name) {
      return base::NO_ID;
    }
    m->name = unique_modifier_name(*ob, clean, m);
  }
  else {
    const Object before = *ob;
    desc->set(ref.data, props::clamp(*desc, value));
    /* A Boolean must not use itself, directly or through others: that loop has no shape. */
    if (desc->type == props::Type::Pointer && uses_object(scene, ob->id, ob->id)) {
      *ob = before;
      return base::NO_ID;
    }
  }
  ob->version++;
  scene.version++;
  return ob->id;
}

}  // namespace scene
