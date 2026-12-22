#pragma once

/* Modifiers: a stack of changes on top of an object's shape, as in Blender.
 * Plain data (undo copies them). The types are registered, see modifier_type.hh.
 * See ai/scene.md, "Modifiers". */

#include <string>
#include <variant>

#include "base/id.hh"

namespace scene {

using ObjectId = base::Id;
using ModifierTypeId = std::string; /* "BOOLEAN": the id of a registered ModifierType. */

/** Join this object with other ones. Like Blender's Boolean modifier, plus `blend` for a smooth
 * joint (easy with SDFs). The other object stays drawn, as in Blender: hide it to see only the
 * result. A hidden object is still used. The other object's result is used (with its own
 * modifiers), so a chain B uses A, C uses B gives C both. */
struct BooleanModifier {
  /* Blender's order. */
  enum Operation : int { INTERSECT = 0, UNION = 1, DIFFERENCE = 2 };
  enum Operand : int { OBJECT = 0, COLLECTION = 1 };

  int operation = DIFFERENCE;
  int operand_type = OBJECT;
  int object = 0;     /* ObjectId, 0 = none. An int so the property system can show it. */
  int collection = 0; /* CollectionId, 0 = none. Every shape inside it (and in its children). */
  float blend = 0.0f; /* Width of the smooth joint in metres. 0 = sharp. */
};

/** Make the shape a hollow shell. Like Blender's Solidify. */
struct SolidifyModifier {
  float thickness = 0.05f;
};

/** Grow the shape by `radius`: all edges become round. */
struct RoundModifier {
  float radius = 0.1f;
};

struct Modifier {
  using Data = std::variant<BooleanModifier, SolidifyModifier, RoundModifier>;

  ModifierTypeId type;
  std::string name;          /* Unique among the object's modifiers: "Boolean", "Boolean.001". */
  bool show_viewport = true; /* Off = skipped, as if it was not there. */
  bool show_expanded = true; /* Its panel is open in the Properties editor. */
  Data data;
};

}  // namespace scene
