#include "props/props.hh"

#include <algorithm>

namespace props {

PropertyDesc &StructDesc::add_raw(std::string id, std::string label, Type type, Value def)
{
  PropertyDesc &p = props.emplace_back();
  p.id = std::move(id);
  p.label = std::move(label);
  p.type = type;
  p.default_value = std::move(def);
  return p;
}

PropertyDesc &StructDesc::add_float(std::string id, std::string label, float default_value)
{
  return add_raw(std::move(id), std::move(label), Type::Float, default_value);
}

PropertyDesc &StructDesc::add_int(std::string id, std::string label, int default_value)
{
  return add_raw(std::move(id), std::move(label), Type::Int, default_value);
}

PropertyDesc &StructDesc::add_bool(std::string id, std::string label, bool default_value)
{
  return add_raw(std::move(id), std::move(label), Type::Bool, default_value);
}

PropertyDesc &StructDesc::add_string(std::string id, std::string label, std::string default_value)
{
  return add_raw(std::move(id), std::move(label), Type::String, std::move(default_value));
}

PropertyDesc &StructDesc::add_vec3(std::string id, std::string label, base::vec3 default_value)
{
  return add_raw(std::move(id), std::move(label), Type::Vec3, default_value);
}

PropertyDesc &StructDesc::add_enum(std::string id,
                                   std::string label,
                                   std::vector<EnumItem> items,
                                   int default_value)
{
  return add_raw(std::move(id), std::move(label), Type::Enum, default_value)
      .set_items(std::move(items));
}

const PropertyDesc *StructDesc::find(const std::string &id) const
{
  for (const PropertyDesc &p : props) {
    if (p.id == id) {
      return &p;
    }
  }
  return nullptr;
}

Value clamp(const PropertyDesc &desc, Value value)
{
  if (float *f = std::get_if<float>(&value)) {
    *f = glm::clamp(*f, desc.min, desc.max);
  }
  else if (base::vec3 *v = std::get_if<base::vec3>(&value)) {
    *v = glm::clamp(*v, base::vec3(desc.min), base::vec3(desc.max));
  }
  else if (int *i = std::get_if<int>(&value)) {
    if (desc.type == Type::Enum) {
      *i = glm::clamp(*i, 0, std::max(int(desc.items.size()) - 1, 0));
    }
    else if (desc.type != Type::Pointer) { /* An id is not a number to keep in a range. */
      *i = int(glm::clamp(float(*i), desc.min, desc.max));
    }
  }
  return value;
}

}  // namespace props
