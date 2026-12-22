#include "editors/space_view3d/camera.hh"

namespace editors::view3d {

static const base::vec3 UP{0.0f, 0.0f, 1.0f};
static const float PITCH_LIMIT = glm::radians(89.0f);

void ViewportCamera::look_at(base::vec3 target)
{
  const base::vec3 d = glm::normalize(target - position);
  yaw = std::atan2(d.y, d.x);
  pitch = glm::clamp(std::asin(d.z), -PITCH_LIMIT, PITCH_LIMIT);
  distance = glm::length(target - position);
}

void ViewportCamera::turn(float yaw_delta, float pitch_delta)
{
  yaw += yaw_delta;
  pitch = glm::clamp(pitch + pitch_delta, -PITCH_LIMIT, PITCH_LIMIT);
}

void ViewportCamera::orbit(float yaw_delta, float pitch_delta)
{
  const base::vec3 p = pivot();
  turn(yaw_delta, pitch_delta);
  position = p - forward() * distance;
}

void ViewportCamera::pan(float right_amount, float up_amount)
{
  position += right() * right_amount + up() * up_amount;
}

void ViewportCamera::zoom(float factor)
{
  const base::vec3 p = pivot();
  distance = glm::clamp(distance * factor, 0.01f, 10000.0f);
  position = p - forward() * distance;
}

void ViewportCamera::frame(base::vec3 center, float radius)
{
  /* The sphere touches the top and bottom of the view; a little more room looks better. */
  distance = 1.2f * radius / std::sin(glm::radians(fov_degrees) * 0.5f);
  position = center - forward() * distance;
}

base::vec3 ViewportCamera::pivot() const
{
  return position + forward() * distance;
}

base::vec3 ViewportCamera::forward() const
{
  return {std::cos(pitch) * std::cos(yaw), std::cos(pitch) * std::sin(yaw), std::sin(pitch)};
}

base::vec3 ViewportCamera::right() const
{
  return glm::normalize(glm::cross(forward(), UP));
}

base::vec3 ViewportCamera::up() const
{
  return glm::cross(right(), forward());
}

base::mat4 ViewportCamera::view_matrix() const
{
  return glm::lookAt(position, position + forward(), UP);
}

base::mat4 ViewportCamera::projection(float aspect) const
{
  return glm::perspective(glm::radians(fov_degrees), aspect, 0.05f, 1000.0f);
}

bool ViewportCamera::to_screen(base::vec3 p, const base::Rect &rect, base::vec2 &out) const
{
  const base::vec4 clip = projection(rect.w / rect.h) * view_matrix() * base::vec4(p, 1.0f);
  if (clip.w <= 1e-6f) {
    return false;
  }
  const base::vec2 ndc = base::vec2(clip) / clip.w;
  out = {rect.x + (ndc.x + 1.0f) * 0.5f * rect.w, rect.y + (1.0f - ndc.y) * 0.5f * rect.h};
  return true;
}

base::vec3 ViewportCamera::ray(const base::Rect &rect, base::vec2 mouse) const
{
  const base::vec2 ndc{(mouse.x - rect.x) / rect.w * 2.0f - 1.0f,
                       1.0f - (mouse.y - rect.y) / rect.h * 2.0f};
  const base::mat4 inv = glm::inverse(projection(rect.w / rect.h) * view_matrix());
  const base::vec4 near = inv * base::vec4(ndc, -1.0f, 1.0f);
  const base::vec4 far = inv * base::vec4(ndc, 1.0f, 1.0f);
  return glm::normalize(base::vec3(far) / far.w - base::vec3(near) / near.w);
}

float ViewportCamera::pixel_size(base::vec3 p, const base::Rect &rect) const
{
  const float depth = std::max(glm::dot(p - position, forward()), 0.01f);
  return 2.0f * depth * std::tan(glm::radians(fov_degrees) * 0.5f) / std::max(rect.h, 1.0f);
}

base::json ViewportCamera::save() const
{
  return {{"position", {position.x, position.y, position.z}},
          {"yaw", yaw},
          {"pitch", pitch},
          {"fov", fov_degrees},
          {"distance", distance}};
}

void ViewportCamera::load(const base::json &state)
{
  if (const auto it = state.find("position"); it != state.end() && it->size() == 3) {
    position = {(*it)[0].get<float>(), (*it)[1].get<float>(), (*it)[2].get<float>()};
  }
  yaw = state.value("yaw", yaw);
  pitch = state.value("pitch", pitch);
  fov_degrees = state.value("fov", fov_degrees);
  distance = state.value("distance", distance);
}

}  // namespace editors::view3d
