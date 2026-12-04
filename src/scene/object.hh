#pragma once

/* An object: a shape, a light or a camera, with a name and a transform.
 * Plain data that can be copied (undo and background jobs rely on that). See ai/scene.md. */

#include <array>
#include <cstdint>
#include <string>
#include <variant>
#include <vector>

#include "base/id.hh"
#include "base/math.hh"
#include "scene/modifier.hh"
#include "sdf/sdf.hh"

namespace scene {

using ShapeTypeId = std::string; /* "sphere", "box": the id of a registered ShapeType. */

struct Transform {
  base::vec3 location{0.0f};
  /* Euler angles in radians, applied X, then Y, then Z (Blender's default "XYZ").
   * Stored as the user typed them, not as a quaternion, so 190° stays 190° and does not
   * come back as -170°. The UI shows degrees. */
  base::vec3 rotation{0.0f};
  /* Per axis. Uneven scale makes SDF distances inexact; sdf_program() fixes that, see there. */
  base::vec3 scale{1.0f};
};

/** Object space → world space: scale, then rotate, then move. */
base::mat4 matrix(const Transform &t);

struct Material {
  base::vec3 color{0.8f};
};

struct SdfShape {
  ShapeTypeId type;
  std::array<float, 8> params{}; /* What each number means is given by the shape type. */
  Material material;
};

struct Light {
  enum class Type { Point, Sun };
  Type type = Type::Point;
  base::vec3 color{1.0f};
  float strength = 1.0f;
};

struct Camera {
  float fov_degrees = 50.0f;
};

struct Object {
  using Data = std::variant<SdfShape, Light, Camera>;

  ObjectId id = base::NO_ID;
  std::string name;
  bool visible = true;
  Transform transform;
  /** Applied in order, top to bottom, as in Blender. Only SDF shapes use them. */
  std::vector<Modifier> modifiers;
  uint64_t version = 0; /* Goes up on every change. See ai/scene.md, "Change tracking". */
  Data data;
};

}  // namespace scene
