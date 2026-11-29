#include "gpu/buffer.hh"

#include <glad/gl.h>

namespace gpu {

UniformBuffer::~UniformBuffer()
{
  if (id_) {
    glDeleteBuffers(1, &id_);
  }
}

void UniformBuffer::upload(const void *data, size_t size)
{
  if (!id_) {
    glGenBuffers(1, &id_);
  }
  glBindBuffer(GL_UNIFORM_BUFFER, id_);
  if (size > capacity_) {
    glBufferData(GL_UNIFORM_BUFFER, GLsizeiptr(size), data, GL_DYNAMIC_DRAW);
    capacity_ = size;
  }
  else {
    glBufferSubData(GL_UNIFORM_BUFFER, 0, GLsizeiptr(size), data);
  }
  glBindBuffer(GL_UNIFORM_BUFFER, 0);
}

void UniformBuffer::bind(int binding) const
{
  glBindBufferBase(GL_UNIFORM_BUFFER, GLuint(binding), id_);
}

}  // namespace gpu
