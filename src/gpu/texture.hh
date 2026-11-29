#pragma once

/* A 2D color texture (RGBA, 8 bits per channel). The viewport image is one; ui::image() shows it. */

namespace gpu {

class Texture {
 public:
  Texture() = default;
  ~Texture();
  Texture(const Texture &) = delete;
  Texture &operator=(const Texture &) = delete;

  /** Give it this size in pixels. The old contents are lost. */
  void resize(int width, int height);

  unsigned id() const
  {
    return id_;
  }
  int width() const
  {
    return width_;
  }
  int height() const
  {
    return height_;
  }

 private:
  unsigned id_ = 0;
  int width_ = 0, height_ = 0;
};

}  // namespace gpu
