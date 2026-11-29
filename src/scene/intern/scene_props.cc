#include "scene/scene_props.hh"

#include <charconv>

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
  /* TODO(roadmap 4): "light", "camera", "material". */
  return {};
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
  desc->set(ref.data, props::clamp(*desc, value));

  /* resolve() already checked the path, so this finds the object. */
  std::string_view rest;
  Object *ob = resolve_object(scene, path, rest);
  ob->version++;
  scene.version++;
  return ob->id;
}

}  // namespace scene
