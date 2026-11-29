#include "gpu/framebuffer.hh"

#include <glad/gl.h>

#include "base/log.hh"

namespace gpu {

Texture::~Texture()
{
  if (id_) {
    glDeleteTextures(1, &id_);
  }
}

void Texture::resize(int width, int height)
{
  if (!id_) {
    glGenTextures(1, &id_);
  }
  glBindTexture(GL_TEXTURE_2D, id_);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  glBindTexture(GL_TEXTURE_2D, 0);
  width_ = width;
  height_ = height;
}

Framebuffer::~Framebuffer()
{
  if (id_) {
    glDeleteFramebuffers(1, &id_);
  }
}

bool Framebuffer::resize(int width, int height)
{
  if (id_ && width == color_.width() && height == color_.height()) {
    return false;
  }
  if (!id_) {
    glGenFramebuffers(1, &id_);
  }
  color_.resize(width, height);
  glBindFramebuffer(GL_FRAMEBUFFER, id_);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, color_.id(), 0);
  if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
    base::log_error("Framebuffer {}x{} is not complete", width, height);
  }
  glBindFramebuffer(GL_FRAMEBUFFER, 0);
  return true;
}

void Framebuffer::bind()
{
  glBindFramebuffer(GL_FRAMEBUFFER, id_);
  glViewport(0, 0, color_.width(), color_.height());
}

void Framebuffer::unbind()
{
  glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

}  // namespace gpu
