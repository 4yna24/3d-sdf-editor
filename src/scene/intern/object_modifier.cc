#include <algorithm>

#include "scene/intern/scene_intern.hh"
#include "scene/modifier_type.hh"
#include "scene/scene.hh"

namespace scene {

Modifier *find_modifier(Object &ob, std::string_view name)
{
  for (Modifier &m : ob.modifiers) {
    if (m.name == name) {
      return &m;
    }
  }
  return nullptr;
}

std::string unique_modifier_name(const Object &ob, std::string_view name, const Modifier *ignore)
{
  return unique_name(name, [&](const std::string &candidate) {
    return std::ranges::any_of(ob.modifiers, [&](const Modifier &m) {
      return &m != ignore && m.name == candidate;
    });
  });
}

/* A change to the stack changes the shape. */
static void changed(Scene &scene, Object &ob)
{
  ob.version++;
  scene.version++;
}

static int modifier_index(const Object &ob, std::string_view name)
{
  for (size_t i = 0; i < ob.modifiers.size(); i++) {
    if (ob.modifiers[i].name == name) {
      return int(i);
    }
  }
  return -1;
}

Modifier *add_modifier(Scene &scene, ObjectId id, const ModifierTypeId &type)
{
  Object *ob = find_object(scene, id);
  if (!ob || !std::holds_alternative<SdfShape>(ob->data) || !modifier_types().find(type)) {
    return nullptr;
  }
  Modifier m = new_modifier(type);
  m.name = unique_modifier_name(*ob, m.name);
  ob->modifiers.push_back(std::move(m));
  changed(scene, *ob);
  return &ob->modifiers.back();
}

bool remove_modifier(Scene &scene, ObjectId id, std::string_view name)
{
  Object *ob = find_object(scene, id);
  const int i = ob ? modifier_index(*ob, name) : -1;
  if (i < 0) {
    return false;
  }
  ob->modifiers.erase(ob->modifiers.begin() + i);
  changed(scene, *ob);
  return true;
}

bool move_modifier(Scene &scene, ObjectId id, std::string_view name, int index)
{
  Object *ob = find_object(scene, id);
  const int from = ob ? modifier_index(*ob, name) : -1;
  if (from < 0) {
    return false;
  }
  const int last = int(ob->modifiers.size()) - 1;
  const int to = index < 0 ? last : std::min(index, last);
  if (to == from) {
    return true;
  }
  Modifier m = std::move(ob->modifiers[from]);
  ob->modifiers.erase(ob->modifiers.begin() + from);
  ob->modifiers.insert(ob->modifiers.begin() + to, std::move(m));
  changed(scene, *ob);
  return true;
}

Modifier *duplicate_modifier(Scene &scene, ObjectId id, std::string_view name)
{
  Object *ob = find_object(scene, id);
  const int i = ob ? modifier_index(*ob, name) : -1;
  if (i < 0) {
    return nullptr;
  }
  Modifier copy = ob->modifiers[i];
  copy.name = unique_modifier_name(*ob, copy.name);
  auto it = ob->modifiers.insert(ob->modifiers.begin() + i + 1, std::move(copy));
  changed(scene, *ob);
  return &*it;
}

/* ------------------------------------------------------------------------------------------ */
/* Which objects a Boolean uses. */

static void shapes_in(const Scene &scene, const Collection &c, std::vector<ObjectId> &out)
{
  for (const ObjectId id : c.objects) {
    const Object *ob = find_object(scene, id);
    if (ob && std::holds_alternative<SdfShape>(ob->data)) {
      out.push_back(id);
    }
  }
  for (const Collection &child : c.children) {
    shapes_in(scene, child, out);
  }
}

std::vector<ObjectId> boolean_operands(const Scene &scene, ObjectId owner, const BooleanModifier &b)
{
  std::vector<ObjectId> out;
  if (b.operand_type == BooleanModifier::OBJECT) {
    const Object *ob = find_object(scene, ObjectId(b.object));
    if (ob && std::holds_alternative<SdfShape>(ob->data)) {
      out.push_back(ob->id);
    }
  }
  else if (const Collection *c = find_collection(scene, CollectionId(b.collection))) {
    shapes_in(scene, *c, out);
  }
  std::erase(out, owner);
  return out;
}

/* Every object `from` uses directly (its switched-on Boolean modifiers). */
static std::vector<ObjectId> direct_uses(const Scene &scene, const Object &from)
{
  std::vector<ObjectId> out;
  for (const Modifier &m : from.modifiers) {
    const auto *b = std::get_if<BooleanModifier>(&m.data);
    if (b && m.show_viewport) {
      const std::vector<ObjectId> ops = boolean_operands(scene, from.id, *b);
      out.insert(out.end(), ops.begin(), ops.end());
    }
  }
  return out;
}

/* Everything `from` uses, at any depth, added to `out`. `out` also stops loops. */
static void collect_uses(const Scene &scene, ObjectId from, std::set<ObjectId> &out)
{
  std::vector<ObjectId> todo{from};
  while (!todo.empty()) {
    const Object *ob = find_object(scene, todo.back());
    todo.pop_back();
    if (!ob) {
      continue;
    }
    for (const ObjectId used : direct_uses(scene, *ob)) {
      if (out.insert(used).second) {
        todo.push_back(used);
      }
    }
  }
}

bool uses_object(const Scene &scene, ObjectId from, ObjectId target)
{
  std::set<ObjectId> used;
  collect_uses(scene, from, used);
  return used.contains(target);
}

std::set<ObjectId> operand_objects(const Scene &scene)
{
  /* Also the objects used by those (a cutter with its own cutter), even when the middle one is
   * hidden: it is still drawn through the first one. */
  std::set<ObjectId> out;
  for (const auto &[id, ob] : scene.objects) {
    if (ob.visible) {
      collect_uses(scene, id, out);
    }
  }
  return out;
}

}  // namespace scene
