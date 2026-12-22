#pragma once

#include <map>
#include <set>
#include <string>
#include <string_view>
#include <vector>

#include "scene/object.hh"

namespace scene {

using CollectionId = base::Id;
/** The "Scene Collection" at the top. Always there, cannot be renamed, moved or removed. */
inline constexpr CollectionId ROOT_COLLECTION = 1;

/** For organising, as in Blender. Does not change any shape.
 * Each object is in exactly one collection. The order of `objects` and `children` means nothing:
 * the Outliner shows them sorted by name. */
struct Collection {
  CollectionId id = base::NO_ID;
  std::string name;
  std::vector<ObjectId> objects;
  std::vector<Collection> children;
};

struct Selection {
  std::set<ObjectId> selected;
  ObjectId active = base::NO_ID; /* The one selected last. The Properties editor shows it. */
  bool operator==(const Selection &) const = default;
};

struct World {
  base::vec3 background{0.05f};
  float ambient = 0.1f;
};

struct Scene {
  std::map<ObjectId, Object> objects;
  Collection root{ROOT_COLLECTION, "Scene Collection", {}, {}};
  /** New objects go here. Clicking a collection in the Outliner makes it active. */
  CollectionId active_collection = ROOT_COLLECTION;
  Selection selection;
  World world;
  ObjectId next_id = 1;
  CollectionId next_collection_id = ROOT_COLLECTION + 1;
  uint64_t version = 0;
};

/* Change the scene only through these functions: they keep ids, collections, names and versions
 * right. */

/* ------------------------------------------------------------------------------------------ */
/* Objects. */

/** Add an object to `collection` (the root when it does not exist).
 * The name is made unique: "Sphere" becomes "Sphere.001" when a "Sphere" exists. */
Object &add_object(Scene &scene,
                   std::string name,
                   Object::Data data,
                   CollectionId collection = ROOT_COLLECTION);
bool remove_object(Scene &scene, ObjectId id);
/** A copy of the object, with a new id and a unique name, in the same collection.
 * Returns its id, or NO_ID when `id` does not exist. */
ObjectId duplicate_object(Scene &scene, ObjectId id);
Object *find_object(Scene &scene, ObjectId id);
const Object *find_object(const Scene &scene, ObjectId id);
/** Give the object a new location, rotation and scale (scale kept inside 0.001..1000, as the
 * Properties editor keeps it). False when the object does not exist. */
bool set_transform(Scene &scene, ObjectId id, const Transform &transform);

/* ------------------------------------------------------------------------------------------ */
/* Names. Object names are unique in the scene, so they can name an object to the user (e.g. the
 * other object of a modifier). Collection names are unique among collections. As in Blender,
 * a taken name gets a number: "Box", "Box.001", "Box.002", ... */

/** `name` itself when it is free (the object `ignore` does not count), else "<name>.001", ...
 * A number already at the end is replaced, so "Box.001" → "Box.002", not "Box.001.001". */
std::string unique_object_name(const Scene &scene, std::string_view name,
                               ObjectId ignore = base::NO_ID);
std::string unique_collection_name(const Scene &scene, std::string_view name,
                                   CollectionId ignore = base::NO_ID);

/** Give the object a new name (made unique; spaces at the ends removed).
 * False when the object does not exist or the name is empty. */
bool rename_object(Scene &scene, ObjectId id, std::string_view name);
const Object *find_object_by_name(const Scene &scene, std::string_view name);

/* ------------------------------------------------------------------------------------------ */
/* Collections. Pointers to collections are only valid until the next change: collections live
 * in vectors. Keep ids instead. */

Collection *find_collection(Scene &scene, CollectionId id);
const Collection *find_collection(const Scene &scene, CollectionId id);
/** The collection that holds the object, or null. */
const Collection *object_collection(const Scene &scene, ObjectId id);
/** The collection that holds collection `id`. Null for the root. */
const Collection *parent_collection(const Scene &scene, CollectionId id);

/** A new empty collection inside `parent`. Returns its id, or NO_ID when `parent` does not exist.
 * The name is made unique: "Collection", "Collection.001", ... */
CollectionId add_collection(Scene &scene, CollectionId parent, std::string_view name = "Collection");
/** Remove a collection. What was in it (objects and collections) moves up to its parent, as
 * Blender's "Delete" does. The root cannot be removed. */
bool remove_collection(Scene &scene, CollectionId id);
bool rename_collection(Scene &scene, CollectionId id, std::string_view name);

/** Move an object into another collection. False when either does not exist. */
bool move_object(Scene &scene, ObjectId id, CollectionId to);
/** Move a collection (with everything in it) into another one. False for the root, or when `to`
 * is the collection itself or inside it (that would make a loop). */
bool move_collection(Scene &scene, CollectionId id, CollectionId to);
/** True when `inner` is `outer` or anywhere inside it. */
bool collection_contains(const Collection &outer, CollectionId inner);

/* ------------------------------------------------------------------------------------------ */
/* Modifiers (code in intern/object_modifier.cc). Found by name, as Blender's operators do;
 * names are unique among one object's modifiers. Only SDF shapes can have them. */

Modifier *find_modifier(Object &ob, std::string_view name);
/** `name`, or "<name>.001", ... so it is unique among the object's modifiers. */
std::string unique_modifier_name(const Object &ob, std::string_view name,
                                 const Modifier *ignore = nullptr);
/** Add a modifier at the end of the stack. Null when the object is not a shape or the type is
 * unknown. */
Modifier *add_modifier(Scene &scene, ObjectId id, const ModifierTypeId &type);
bool remove_modifier(Scene &scene, ObjectId id, std::string_view name);
/** Move a modifier to `index` in the stack (clamped; -1 = last). */
bool move_modifier(Scene &scene, ObjectId id, std::string_view name, int index);
/** A copy, placed right below the original. Null when not found. */
Modifier *duplicate_modifier(Scene &scene, ObjectId id, std::string_view name);

/** The shapes one Boolean modifier of `owner` uses: its object, or every shape in its collection
 * (and the collections inside). Never `owner` itself. */
std::vector<ObjectId> boolean_operands(const Scene &scene, ObjectId owner, const BooleanModifier &b);
/** True when drawing `from` needs `target`, through Boolean modifiers at any depth.
 * uses_object(a, a) is true only when a's modifiers make a loop. */
bool uses_object(const Scene &scene, ObjectId from, ObjectId target);

/* ------------------------------------------------------------------------------------------ */
/* Selection. Does not change scene.version. */

/** Select an object and make it active. `extend` = keep the others selected (Shift+click).
 * An id that does not exist changes nothing. */
void select(Scene &scene, ObjectId id, bool extend);
/** Take one object out of the selection. */
void deselect(Scene &scene, ObjectId id);
void deselect_all(Scene &scene);
bool is_selected(const Scene &scene, ObjectId id);

}  // namespace scene
