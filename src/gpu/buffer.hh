#pragma once

/* A uniform buffer (UBO): a block of data that shaders read. The SDF primitives are one. */

#include <cstddef>

namespace gpu {

class UniformBuffer {
 public:
  UniformBuffer() = default;
  ~UniformBuffer();
  UniformBuffer(const UniformBuffer &) = delete; /* Owns an OpenGL object: no copies. */
  UniformBuffer &operator=(const UniformBuffer &) = delete;

  /** Replace the contents. The buffer grows when needed. */
  void upload(const void *data, size_t size);
  /** Make it readable by shaders at `binding`, see Shader::bind_uniform_block(). */
  void bind(int binding) const;

 private:
  unsigned id_ = 0;
  size_t capacity_ = 0;
};

}  // namespace gpu
