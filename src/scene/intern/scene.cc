#include "scene/scene.hh"

#include <algorithm>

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

Object &add_object(Scene &scene, std::string name, Object::Data data)
{
  const ObjectId id = scene.next_id++;
  Object &ob = scene.objects[id];
  ob.id = id;
  ob.name = std::move(name);
  ob.data = std::move(data);
  scene.root.objects.push_back(id);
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
  scene.selection.selected.erase(id);
  if (scene.selection.active == id) {
    scene.selection.active = base::NO_ID;
  }
  scene.version++;
  return true;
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

/* Selection does not bump scene.version: it changes no shape data, so nothing on the GPU or in
 * a mesh has to be rebuilt. Editors learn about it from a Selection notifier instead. */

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
