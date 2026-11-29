#pragma once

/* A compiled and linked GLSL program (vertex + fragment shader). */

#include <string>

#include "base/math.hh"

namespace gpu {

class Shader {
 public:
  Shader() = default;
  ~Shader();
  Shader(const Shader &) = delete;
  Shader &operator=(const Shader &) = delete;

  /** Compile and link. On failure the GLSL errors are logged and false is returned. */
  bool compile(const std::string &vertex_source, const std::string &fragment_source);
  bool valid() const
  {
    return program_ != 0;
  }

  /** Use this program for the next draw. Uniforms are set on the bound program. */
  void bind() const;
  void set_int(const char *name, int value) const;
  void set_float(const char *name, float value) const;
  void set_vec3(const char *name, base::vec3 value) const;
  void set_mat4(const char *name, const base::mat4 &value) const;
  /** Connect `uniform <name> { ... }` in the shader to UniformBuffer::bind(binding). */
  void bind_uniform_block(const char *name, int binding) const;

 private:
  unsigned program_ = 0;
};

}  // namespace gpu
