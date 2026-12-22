#pragma once

/* Describe a value once (name, type, range). The Properties editor, Preferences, save/load,
 * undo and operator inputs all read that description. See ai/scene.md, "Property descriptions".
 *
 * props knows nothing about scenes. The module that owns the data fills in get/set, and turns a
 * path ("objects/42/transform/location") into a Ref. See scene/scene_props.hh. */

#include <functional>
#include <map>
#include <string>
#include <variant>
#include <vector>

#include "base/math.hh"

namespace props {

/* Enum: an int, the index into `items`. Pointer: an int id of another piece of data (an object,
 * a collection); `pointer_type` says which. props cannot list them, the owner of the data does. */
enum class Type { Bool, Int, Float, Vec3, Color, Enum, String, Pointer };
enum class Unit { None, Length, Angle };

using Value = std::variant<bool, int, float, base::vec3, std::string>;

/** One choice of an enum property. */
struct EnumItem {
  std::string id;    /* "UNION" */
  std::string label; /* "Union" */
  std::string tooltip;
};

/** One property: what it is called, its type, its limits. */
struct PropertyDesc {
  std::string id;      /* "radius": used in paths and files. */
  std::string label;   /* "Radius": shown in the UI. */
  std::string tooltip;
  Type type = Type::Float;
  Value default_value;
  float min = -1e9f, max = 1e9f;
  Unit unit = Unit::None;
  std::vector<EnumItem> items; /* Type::Enum */
  std::string pointer_type;    /* Type::Pointer: "OBJECT", "COLLECTION" */

  /* How to read and write the value in a piece of data (the `data` of a Ref).
   * Empty for descriptions that only describe (operator inputs). */
  std::function<Value(const void *data)> get;
  std::function<void(void *data, const Value &value)> set;
  /** Shown in the UI only when this is true (e.g. "Object" only when the operand is an object).
   * Empty = always. */
  std::function<bool(const void *data)> visible;

  PropertyDesc &range(float lo, float hi)
  {
    min = lo;
    max = hi;
    return *this;
  }
  PropertyDesc &set_unit(Unit u)
  {
    unit = u;
    return *this;
  }
  PropertyDesc &set_tooltip(std::string text)
  {
    tooltip = std::move(text);
    return *this;
  }
  PropertyDesc &set_items(std::vector<EnumItem> list)
  {
    items = std::move(list);
    return *this;
  }
  PropertyDesc &set_pointer_type(std::string t)
  {
    pointer_type = std::move(t);
    return *this;
  }
  PropertyDesc &set_visible(std::function<bool(const void *data)> fn)
  {
    visible = std::move(fn);
    return *this;
  }
  bool shown(const void *data) const
  {
    return !visible || visible(data);
  }
};

/** The list of properties of one type (a shape type, the preferences, an operator's inputs). */
struct StructDesc {
  std::vector<PropertyDesc> props;

  PropertyDesc &add_float(std::string id, std::string label, float default_value);
  PropertyDesc &add_int(std::string id, std::string label, int default_value);
  PropertyDesc &add_bool(std::string id, std::string label, bool default_value);
  PropertyDesc &add_string(std::string id, std::string label, std::string default_value = {});
  PropertyDesc &add_vec3(std::string id, std::string label, base::vec3 default_value);
  /** An int that picks one of `items` (drawn as a row of buttons). */
  PropertyDesc &add_enum(std::string id, std::string label, std::vector<EnumItem> items,
                         int default_value = 0);

  /** A property stored in a field of struct T, e.g. add_member(&Transform::location, ...).
   * Fills get/set, so the field can be shown, changed and saved by its id. */
  template<class T, class V>
  PropertyDesc &add_member(V T::*field, std::string id, std::string label, Type type)
  {
    PropertyDesc &p = add_raw(std::move(id), std::move(label), type, V{});
    p.get = [field](const void *data) { return Value(static_cast<const T *>(data)->*field); };
    p.set = [field](void *data, const Value &value) {
      if (const V *v = std::get_if<V>(&value)) {
        static_cast<T *>(data)->*field = *v;
      }
    };
    return p;
  }

  const PropertyDesc *find(const std::string &id) const;

 private:
  PropertyDesc &add_raw(std::string id, std::string label, Type type, Value default_value);
};

/** One piece of data and its description: enough to show, change or save it.
 * Blender calls this a PointerRNA. Only valid during one call (it holds a raw pointer). */
struct Ref {
  const StructDesc *desc = nullptr;
  void *data = nullptr;

  explicit operator bool() const
  {
    return desc && data;
  }
};

/** `value` kept inside the property's min/max (each component for vec3). */
Value clamp(const PropertyDesc &desc, Value value);

/** Named values, e.g. the inputs an operator runs with. */
class Values {
 public:
  void set(const std::string &id, Value value)
  {
    values_[id] = std::move(value);
  }
  /** Set every value of `other` here (overwriting the same ids). */
  void merge(const Values &other)
  {
    for (const auto &[id, value] : other.values_) {
      values_[id] = value;
    }
  }
  bool has(const std::string &id) const
  {
    return values_.contains(id);
  }
  /** The value of any type, or null. */
  const Value *find(const std::string &id) const
  {
    auto it = values_.find(id);
    return it == values_.end() ? nullptr : &it->second;
  }
  /** The value, or `fallback` when it is missing or has another type. */
  template<class T> T get(const std::string &id, T fallback = {}) const
  {
    auto it = values_.find(id);
    if (it == values_.end()) {
      return fallback;
    }
    const T *v = std::get_if<T>(&it->second);
    return v ? *v : fallback;
  }

 private:
  std::map<std::string, Value> values_;
};

}  // namespace props
