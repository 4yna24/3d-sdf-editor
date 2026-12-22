#include "scene/scene.hh"

#include "scene/intern/scene_intern.hh"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <functional>

namespace scene {

base::mat4 matrix(const Transform &t)
{
  base::mat4 m = glm::translate(base::mat4(1.0f), t.location);
  /* XYZ order: X is applied first, so it is the rightmost factor. */
  m = glm::rotate(m, t.rotation.z, base::vec3(0, 0, 1));
  m = glm::rotate(m, t.rotation.y, base::vec3(0, 1, 0));
  m = glm::rotate(m, t.rotation.x, base::vec3(1, 0, 0));
  return glm::scale(m, t.scale);
}

/* ------------------------------------------------------------------------------------------ */
/* Collections: helpers. */

static Collection *find_in(Collection &c, CollectionId id)
{
  if (c.id == id) {
    return &c;
  }
  for (Collection &child : c.children) {
    if (Collection *found = find_in(child, id)) {
      return found;
    }
  }
  return nullptr;
}

static Collection *parent_in(Collection &c, CollectionId id)
{
  for (Collection &child : c.children) {
    if (child.id == id) {
      return &c;
    }
    if (Collection *found = parent_in(child, id)) {
      return found;
    }
  }
  return nullptr;
}

static Collection *holder_of(Collection &c, ObjectId id)
{
  if (std::ranges::find(c.objects, id) != c.objects.end()) {
    return &c;
  }
  for (Collection &child : c.children) {
    if (Collection *found = holder_of(child, id)) {
      return found;
    }
  }
  return nullptr;
}

static void for_each_collection(const Collection &c, const std::function<void(const Collection &)> &fn)
{
  fn(c);
  for (const Collection &child : c.children) {
    for_each_collection(child, fn);
  }
}

Collection *find_collection(Scene &scene, CollectionId id)
{
  return find_in(scene.root, id);
}

const Collection *find_collection(const Scene &scene, CollectionId id)
{
  return find_in(const_cast<Collection &>(scene.root), id);
}

const Collection *object_collection(const Scene &scene, ObjectId id)
{
  return holder_of(const_cast<Collection &>(scene.root), id);
}

const Collection *parent_collection(const Scene &scene, CollectionId id)
{
  return parent_in(const_cast<Collection &>(scene.root), id);
}

bool collection_contains(const Collection &outer, CollectionId inner)
{
  return find_in(const_cast<Collection &>(outer), inner) != nullptr;
}

/* ------------------------------------------------------------------------------------------ */
/* Names. */

std::string trimmed(std::string_view name)
{
  const auto is_space = [](char c) { return std::isspace(static_cast<unsigned char>(c)) != 0; };
  while (!name.empty() && is_space(name.front())) {
    name.remove_prefix(1);
  }
  while (!name.empty() && is_space(name.back())) {
    name.remove_suffix(1);
  }
  return std::string(name);
}

/* "Box.012" → "Box". Only a dot followed by digits counts, as in Blender. */
static std::string_view without_number(std::string_view name)
{
  const size_t dot = name.rfind('.');
  if (dot == std::string_view::npos || dot == 0 || dot + 1 == name.size()) {
    return name;
  }
  for (size_t i = dot + 1; i < name.size(); i++) {
    if (!std::isdigit(static_cast<unsigned char>(name[i]))) {
      return name;
    }
  }
  return name.substr(0, dot);
}

/* The first of "name", "base.001", "base.002", ... that is not taken. */
std::string unique_name(std::string_view name,
                               const std::function<bool(const std::string &)> &taken)
{
  std::string wanted(name);
  if (!taken(wanted)) {
    return wanted;
  }
  const std::string base(without_number(name));
  for (int n = 1;; n++) {
    char number[16];
    std::snprintf(number, sizeof(number), ".%03d", n);
    std::string candidate = base + number;
    if (!taken(candidate)) {
      return candidate;
    }
  }
}

std::string unique_object_name(const Scene &scene, std::string_view name, ObjectId ignore)
{
  return unique_name(name, [&](const std::string &candidate) {
    for (const auto &[id, ob] : scene.objects) {
      if (id != ignore && ob.name == candidate) {
        return true;
      }
    }
    return false;
  });
}

std::string unique_collection_name(const Scene &scene, std::string_view name, CollectionId ignore)
{
  return unique_name(name, [&](const std::string &candidate) {
    bool found = false;
    for_each_collection(scene.root, [&](const Collection &c) {
      found |= c.id != ignore && c.name == candidate;
    });
    return found;
  });
}

bool rename_object(Scene &scene, ObjectId id, std::string_view name)
{
  Object *ob = find_object(scene, id);
  const std::string clean = trimmed(name);
  if (!ob || clean.empty()) {
    return false;
  }
  ob->name = unique_object_name(scene, clean, id);
  ob->version++;
  scene.version++;
  return true;
}

const Object *find_object_by_name(const Scene &scene, std::string_view name)
{
  for (const auto &[id, ob] : scene.objects) {
    if (ob.name == name) {
      return &ob;
    }
  }
  return nullptr;
}

/* ------------------------------------------------------------------------------------------ */
/* Objects. */

Object &add_object(Scene &scene, std::string name, Object::Data data, CollectionId collection)
{
  const ObjectId id = scene.next_id++;
  std::string unique = unique_object_name(scene, name);
  Object &ob = scene.objects[id];
  ob.id = id;
  ob.name = std::move(unique);
  ob.data = std::move(data);
  Collection *into = find_collection(scene, collection);
  (into ? into : &scene.root)->objects.push_back(id);
  scene.version++;
  return ob;
}

static void remove_from_collection(Collection &c, ObjectId id)
{
  std::erase(c.objects, id);
  for (Collection &child : c.children) {
    remove_from_collection(child, id);
  }
}

bool remove_object(Scene &scene, ObjectId id)
{
  if (scene.objects.erase(id) == 0) {
    return false;
  }
  remove_from_collection(scene.root, id);
  /* Boolean modifiers that used it now use nothing, as in Blender. */
  for (auto &[other_id, other] : scene.objects) {
    for (Modifier &m : other.modifiers) {
      if (auto *b = std::get_if<BooleanModifier>(&m.data); b && b->object == int(id)) {
        b->object = 0;
        other.version++;
      }
    }
  }
  scene.selection.selected.erase(id);
  if (scene.selection.active == id) {
    scene.selection.active = base::NO_ID;
  }
  scene.version++;
  return true;
}

ObjectId duplicate_object(Scene &scene, ObjectId id)
{
  const Object *source = find_object(scene, id);
  if (!source) {
    return base::NO_ID;
  }
  const Collection *holder = object_collection(scene, id);
  /* `source` stays valid: adding to a std::map does not move the other entries. */
  Object &ob = add_object(scene, source->name, source->data, holder ? holder->id : ROOT_COLLECTION);
  ob.visible = source->visible;
  ob.transform = source->transform;
  return ob.id;
}

Object *find_object(Scene &scene, ObjectId id)
{
  auto it = scene.objects.find(id);
  return it == scene.objects.end() ? nullptr : &it->second;
}

const Object *find_object(const Scene &scene, ObjectId id)
{
  auto it = scene.objects.find(id);
  return it == scene.objects.end() ? nullptr : &it->second;
}

/* ------------------------------------------------------------------------------------------ */
/* Collections. */

CollectionId add_collection(Scene &scene, CollectionId parent, std::string_view name)
{
  Collection *into = find_collection(scene, parent);
  const std::string clean = trimmed(name);
  if (!into) {
    return base::NO_ID;
  }
  Collection c;
  c.id = scene.next_collection_id++;
  c.name = unique_collection_name(scene, clean.empty() ? "Collection" : clean);
  const CollectionId id = c.id;
  into->children.push_back(std::move(c));
  scene.version++;
  return id;
}

bool remove_collection(Scene &scene, CollectionId id)
{
  if (id == ROOT_COLLECTION) {
    return false;
  }
  Collection *parent = parent_in(scene.root, id);
  if (!parent) {
    return false;
  }
  auto it = std::ranges::find(parent->children, id, &Collection::id);
  Collection removed = std::move(*it);
  parent->children.erase(it);
  /* Its contents move up one level. */
  parent->objects.insert(parent->objects.end(), removed.objects.begin(), removed.objects.end());
  for (Collection &child : removed.children) {
    parent->children.push_back(std::move(child));
  }
  if (!find_collection(scene, scene.active_collection)) {
    scene.active_collection = parent->id;
  }
  for (auto &[ob_id, ob] : scene.objects) {
    for (Modifier &m : ob.modifiers) {
      if (auto *b = std::get_if<BooleanModifier>(&m.data); b && b->collection == int(id)) {
        b->collection = 0;
        ob.version++;
      }
    }
  }
  scene.version++;
  return true;
}

bool rename_collection(Scene &scene, CollectionId id, std::string_view name)
{
  Collection *c = find_collection(scene, id);
  const std::string clean = trimmed(name);
  if (!c || id == ROOT_COLLECTION || clean.empty()) {
    return false;
  }
  /* unique_collection_name() looks at every collection; `c` stays valid, nothing is added. */
  c->name = unique_collection_name(scene, clean, id);
  scene.version++;
  return true;
}

bool move_object(Scene &scene, ObjectId id, CollectionId to)
{
  Collection *target = find_collection(scene, to);
  Collection *holder = holder_of(scene.root, id);
  if (!target || !holder || !find_object(scene, id)) {
    return false;
  }
  if (holder == target) {
    return true; /* Already there. */
  }
  std::erase(holder->objects, id);
  target->objects.push_back(id);
  scene.version++;
  return true;
}

bool move_collection(Scene &scene, CollectionId id, CollectionId to)
{
  if (id == ROOT_COLLECTION) {
    return false;
  }
  Collection *moving = find_collection(scene, id);
  Collection *parent = parent_in(scene.root, id);
  if (!moving || !parent || !find_collection(scene, to) || collection_contains(*moving, to)) {
    return false;
  }
  if (parent->id == to) {
    return true; /* Already there. */
  }
  /* Take it out first. That changes the vectors, so find the target again afterwards. */
  auto it = std::ranges::find(parent->children, id, &Collection::id);
  Collection taken = std::move(*it);
  parent->children.erase(it);
  find_collection(scene, to)->children.push_back(std::move(taken));
  scene.version++;
  return true;
}

/* ------------------------------------------------------------------------------------------ */
/* Selection does not bump scene.version: it changes no shape data, so nothing on the GPU or in
 * a mesh has to be rebuilt. Editors learn about it from a Selection notifier instead. */

bool set_transform(Scene &scene, ObjectId id, const Transform &transform)
{
  Object *ob = find_object(scene, id);
  if (!ob) {
    return false;
  }
  ob->transform = transform;
  ob->transform.scale = glm::clamp(transform.scale, base::vec3(0.001f), base::vec3(1000.0f));
  ob->version++;
  scene.version++;
  return true;
}

void select(Scene &scene, ObjectId id, bool extend)
{
  if (!find_object(scene, id)) {
    return;
  }
  if (!extend) {
    scene.selection.selected.clear();
  }
  scene.selection.selected.insert(id);
  scene.selection.active = id;
}

void deselect(Scene &scene, ObjectId id)
{
  scene.selection.selected.erase(id);
  if (scene.selection.active == id) {
    scene.selection.active = base::NO_ID;
  }
}

void deselect_all(Scene &scene)
{
  scene.selection.selected.clear();
  scene.selection.active = base::NO_ID;
}

bool is_selected(const Scene &scene, ObjectId id)
{
  return scene.selection.selected.contains(id);
}

}  // namespace scene
