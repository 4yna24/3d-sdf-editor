#pragma once

#include "base/math.hh"

namespace draw {

/** What a draw engine needs from a viewport. The viewport camera makes it. */
struct View {
  base::mat4 view{1.0f};       /* World → camera space. */
  base::mat4 projection{1.0f}; /* Camera space → screen. */
  int width = 0;               /* Image size in pixels. */
  int height = 0;
  base::vec3 camera_position{0.0f};
};

}  // namespace draw
