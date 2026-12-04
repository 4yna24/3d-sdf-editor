#include "draw/engines/raymarch/raymarch_engine.hh"

#include <string>

#include "draw/engine.hh"
#include "draw/gpu_scene.hh"
#include "gpu/gpu.hh"
#include "gpu/shader.hh"
#include "sdf/sdf.hh"

/* sdf_library.glsl + shaders/raymarch.frag.glsl, put into the program by CMake. */
extern const char raymarch_fragment_source[];

namespace draw {

/* One triangle bigger than the screen; the GPU cuts it to the image. Makes `ndc` for each pixel. */
static const char *VERTEX_SOURCE = R"(
out vec2 ndc;
void main()
{
  const vec2 corners[3] = vec2[3](vec2(-1.0, -1.0), vec2(3.0, -1.0), vec2(-1.0, 3.0));
  ndc = corners[gl_VertexID];
  gl_Position = vec4(ndc, 0.0, 1.0);
}
)";

static constexpr int PRIMITIVES_BINDING = 0;
static constexpr int CODE_BINDING = 1;

class RaymarchEngine : public Engine {
 public:
  void sync(const scene::Scene &scene) override
  {
    gpu_scene_.sync(scene);
  }

  void draw(const View &view, gpu::Framebuffer &target) override
  {
    if (!ensure_shader()) {
      return;
    }
    target.bind();
    shader_.bind();
    shader_.set_mat4("inv_view_proj", glm::inverse(view.projection * view.view));
    shader_.set_vec3("camera_pos", view.camera_position);
    shader_.set_int("code_count", gpu_scene_.code_count());
    shader_.set_int("has_light", gpu_scene_.has_light() ? 1 : 0);
    shader_.set_vec3("light_pos", gpu_scene_.light_position());
    gpu_scene_.bind(PRIMITIVES_BINDING, CODE_BINDING);
    gpu::draw_fullscreen_triangle();
    gpu::Framebuffer::unbind();
  }

 private:
  gpu::Shader shader_;
  bool shader_tried_ = false; /* Compile once; a broken shader is reported once, not every frame. */
  GpuScene gpu_scene_;

  bool ensure_shader()
  {
    if (!shader_tried_) {
      shader_tried_ = true;
      const std::string header = std::string(gpu::glsl_version()) + "\n";
      const std::string fragment = header + "#define MAX_PRIMITIVES " +
                                   std::to_string(MAX_PRIMITIVES) + "\n" +
                                   "#define MAX_CODE " + std::to_string(MAX_CODE) + "\n" +
                                   "#define MAX_STACK " + std::to_string(sdf::MAX_STACK) + "\n" +
                                   raymarch_fragment_source;
      if (shader_.compile(header + VERTEX_SOURCE, fragment)) {
        shader_.bind_uniform_block("Primitives", PRIMITIVES_BINDING);
        shader_.bind_uniform_block("Code", CODE_BINDING);
      }
    }
    return shader_.valid();
  }
};

void register_raymarch_engine()
{
  register_engine({"RAYMARCH", "Ray march", [] { return std::make_unique<RaymarchEngine>(); }});
}

}  // namespace draw
