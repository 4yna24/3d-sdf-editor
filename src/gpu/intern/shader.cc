#include "gpu/shader.hh"

#include <glad/gl.h>

#include "base/log.hh"

namespace gpu {

static GLuint compile_stage(GLenum stage, const std::string &source)
{
  GLuint id = glCreateShader(stage);
  const char *text = source.c_str();
  glShaderSource(id, 1, &text, nullptr);
  glCompileShader(id);
  GLint ok = 0;
  glGetShaderiv(id, GL_COMPILE_STATUS, &ok);
  if (!ok) {
    char log[4096];
    glGetShaderInfoLog(id, sizeof(log), nullptr, log);
    base::log_error("{} shader does not compile:\n{}",
                    stage == GL_VERTEX_SHADER ? "Vertex" : "Fragment",
                    log);
    glDeleteShader(id);
    return 0;
  }
  return id;
}

Shader::~Shader()
{
  if (program_) {
    glDeleteProgram(program_);
  }
}

bool Shader::compile(const std::string &vertex_source, const std::string &fragment_source)
{
  const GLuint vs = compile_stage(GL_VERTEX_SHADER, vertex_source);
  const GLuint fs = compile_stage(GL_FRAGMENT_SHADER, fragment_source);
  if (!vs || !fs) {
    glDeleteShader(vs);
    glDeleteShader(fs);
    return false;
  }
  GLuint program = glCreateProgram();
  glAttachShader(program, vs);
  glAttachShader(program, fs);
  glLinkProgram(program);
  glDeleteShader(vs); /* The program keeps what it needs. */
  glDeleteShader(fs);

  GLint ok = 0;
  glGetProgramiv(program, GL_LINK_STATUS, &ok);
  if (!ok) {
    char log[4096];
    glGetProgramInfoLog(program, sizeof(log), nullptr, log);
    base::log_error("Shader does not link:\n{}", log);
    glDeleteProgram(program);
    return false;
  }
  if (program_) {
    glDeleteProgram(program_);
  }
  program_ = program;
  return true;
}

void Shader::bind() const
{
  glUseProgram(program_);
}

void Shader::set_int(const char *name, int value) const
{
  glUniform1i(glGetUniformLocation(program_, name), value);
}

void Shader::set_float(const char *name, float value) const
{
  glUniform1f(glGetUniformLocation(program_, name), value);
}

void Shader::set_vec3(const char *name, base::vec3 value) const
{
  glUniform3f(glGetUniformLocation(program_, name), value.x, value.y, value.z);
}

void Shader::set_mat4(const char *name, const base::mat4 &value) const
{
  glUniformMatrix4fv(glGetUniformLocation(program_, name), 1, GL_FALSE, &value[0][0]);
}

void Shader::bind_uniform_block(const char *name, int binding) const
{
  const GLuint index = glGetUniformBlockIndex(program_, name);
  if (index != GL_INVALID_INDEX) {
    glUniformBlockBinding(program_, index, GLuint(binding));
  }
}

}  // namespace gpu
