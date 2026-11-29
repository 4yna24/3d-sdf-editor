#pragma once

/* The camera of one 3D Viewport. Not a scene object: each viewport has its own, saved with the
 * layout, not with the scene. A Camera *object* in the scene is a different thing (renders later).
 * Z is up, as in Blender. */

#include "base/json.hh"
#include "base/math.hh"

namespace editors::view3d {

struct ViewportCamera {
  base::vec3 position{9.0f, -8.0f, 6.0f};
  float yaw = 0.0f;   /* Radians around Z. 0 = looking along +X, grows to the left. */
  float pitch = 0.0f; /* Radians. 0 = level, positive = looking up. Kept inside ±89°. */
  float fov_degrees = 50.0f;

  ViewportCamera()
  {
    look_at({0.0f, 0.0f, 0.0f});
  }

  /** Turn to look at `target` from where it is. */
  void look_at(base::vec3 target);
  /** Turn by these angles (radians); pitch stays inside ±89° so "up" never flips. */
  void turn(float yaw_delta, float pitch_delta);

  base::vec3 forward() const; /* Where it looks. */
  base::vec3 right() const;   /* Always level (no roll). */

  base::mat4 view_matrix() const;
  base::mat4 projection(float aspect) const;

  base::json save() const;
  void load(const base::json &state);

  bool operator==(const ViewportCamera &) const = default;
};

}  // namespace editors::view3d
