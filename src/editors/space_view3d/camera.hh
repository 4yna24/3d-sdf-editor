#pragma once

/* The camera of one 3D Viewport. Not a scene object: each viewport has its own, saved with the
 * layout, not with the scene. A Camera *object* in the scene is a different thing (renders later).
 * Z is up, as in Blender.
 *
 * The pivot is the point the view orbits around and zooms toward: `distance` ahead of the
 * camera. Blender's view works the same way (it stores the pivot and the distance). */

#include "base/json.hh"
#include "base/math.hh"
#include "base/rect.hh"

namespace editors::view3d {

struct ViewportCamera {
  base::vec3 position{9.0f, -8.0f, 6.0f};
  float yaw = 0.0f;   /* Radians around Z. 0 = looking along +X, grows to the left. */
  float pitch = 0.0f; /* Radians. 0 = level, positive = looking up. Kept inside ±89°. */
  float fov_degrees = 50.0f;
  float distance = 1.0f; /* From the camera to the pivot, along forward(). */

  ViewportCamera()
  {
    look_at({0.0f, 0.0f, 0.0f});
  }

  /** Turn to look at `target` from where it is. `target` becomes the pivot. */
  void look_at(base::vec3 target);
  /** Turn on the spot by these angles (radians); pitch stays inside ±89° so "up" never flips.
   * The pivot turns with the camera (fly mode). */
  void turn(float yaw_delta, float pitch_delta);

  /** Turn around the pivot (middle mouse). */
  void orbit(float yaw_delta, float pitch_delta);
  /** Move sideways and up/down, never forward (Shift + middle mouse). The pivot moves along. */
  void pan(float right_amount, float up_amount);
  /** Move toward the pivot (< 1) or away from it (> 1). Never past it (the wheel). */
  void zoom(float factor);
  /** Keep the direction, move so a sphere at `center` fills the view. It becomes the pivot. */
  void frame(base::vec3 center, float radius);

  base::vec3 pivot() const;
  base::vec3 forward() const; /* Where it looks. */
  base::vec3 right() const;   /* Always level (no roll). */
  base::vec3 up() const;      /* Up on the screen. */

  base::mat4 view_matrix() const;
  base::mat4 projection(float aspect) const;

  /* Screen ↔ world, for a viewport drawn into `rect` (window units). */

  /** Where world point `p` is on screen. False when it is behind the camera. */
  bool to_screen(base::vec3 p, const base::Rect &rect, base::vec2 &out) const;
  /** The direction of the ray from the camera through `mouse`. */
  base::vec3 ray(const base::Rect &rect, base::vec2 mouse) const;
  /** Metres per pixel at the depth of `p`: moving the mouse one pixel moves a thing there this
   * much (pan, moving objects, gizmo size). */
  float pixel_size(base::vec3 p, const base::Rect &rect) const;

  base::json save() const;
  void load(const base::json &state);

  bool operator==(const ViewportCamera &) const = default;
};

}  // namespace editors::view3d
