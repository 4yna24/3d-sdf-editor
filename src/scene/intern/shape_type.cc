#include "scene/shape_type.hh"

#include "base/log.hh"
#include "scene/shapes/shapes.hh"

namespace scene {

ShapeType &ShapeTypes::add(ShapeTypeId id, std::string label, sdf::PrimType prim)
{
  ShapeType &t = types_.emplace_back();
  t.id = std::move(id);
  t.label = std::move(label);
  t.prim = prim;
  return t;
}

const ShapeType *ShapeTypes::find(const ShapeTypeId &id) const
{
  for (const ShapeType &t : types_) {
    if (t.id == id) {
      return &t;
    }
  }
  return nullptr;
}

/* The shape files only describe their numbers (add_float). Here every number learns where it is
 * stored: property i lives in SdfShape::params[i]. The `data` of a shape Ref is params.data(),
 * so get/set read and write slot i of that float array. */
void ShapeTypes::link_params()
{
  for (ShapeType &t : types_) {
    if (t.params.props.size() > SdfShape{}.params.size()) {
      base::log_error("Shape '{}' has more numbers than SdfShape::params can hold", t.id);
      t.params.props.resize(SdfShape{}.params.size());
    }
    for (size_t i = 0; i < t.params.props.size(); i++) {
      props::PropertyDesc &p = t.params.props[i];
      p.get = [i](const void *data) { return props::Value(static_cast<const float *>(data)[i]); };
      p.set = [i](void *data, const props::Value &value) {
        if (const float *v = std::get_if<float>(&value)) {
          static_cast<float *>(data)[i] = *v;
        }
      };
    }
  }
}

ShapeTypes &shape_types()
{
  static ShapeTypes types;
  return types;
}

void register_shapes()
{
  ShapeTypes &types = shape_types();
  if (!types.all().empty()) {
    return; /* Already done. */
  }
  /* The order here is the order in the Add menu. */
  register_sphere(types);
  register_box(types);
  register_round_box(types);
  register_box_frame(types);
  register_ellipsoid(types);
  register_cylinder(types);
  register_cone(types);
  register_round_cone(types);
  register_capsule(types);
  register_torus(types);
  register_capped_torus(types);
  register_link(types);
  register_hex_prism(types);
  register_tri_prism(types);
  register_octahedron(types);
  register_pyramid(types);
  register_cut_sphere(types);
  register_hollow_sphere(types);

  types.link_params();
}

SdfShape new_shape(const ShapeTypeId &type)
{
  SdfShape shape;
  shape.type = type;
  const ShapeType *t = shape_types().find(type);
  if (!t) {
    base::log_warning("Unknown shape type '{}'", type);
    return shape;
  }
  for (size_t i = 0; i < t->params.props.size() && i < shape.params.size(); i++) {
    if (const float *v = std::get_if<float>(&t->params.props[i].default_value)) {
      shape.params[i] = *v;
    }
  }
  return shape;
}

}  // namespace scene
