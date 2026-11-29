#pragma once

/* Something to draw into instead of the window: an offscreen image. Each 3D viewport has one,
 * so it can show its last image again when nothing changed.
 * TODO(later): a depth texture, when overlays are drawn in a second pass. */

#include "gpu/texture.hh"

namespace gpu {

class Framebuffer {
 public:
  Framebuffer() = default;
  ~Framebuffer();
  Framebuffer(const Framebuffer &) = delete;
  Framebuffer &operator=(const Framebuffer &) = delete;

  /** Make sure the image has this size in pixels. True when it changed (the old image is lost). */
  bool resize(int width, int height);

  /** Draw into this image from now on. Also sets the OpenGL viewport to its size. */
  void bind();
  /** Draw into the window again. */
  static void unbind();

  const Texture &color() const
  {
    return color_;
  }
  int width() const
  {
    return color_.width();
  }
  int height() const
  {
    return color_.height();
  }

 private:
  unsigned id_ = 0;
  Texture color_;
};

}  // namespace gpu
