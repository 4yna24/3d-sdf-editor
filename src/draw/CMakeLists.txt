# Draws the 3D view: draw engines (ray march, mesh) and overlays. See ai/rendering.md.
sdfe_add_module(draw
  SOURCES
    intern/engine.cc
    intern/gpu_scene.cc
    engines/raymarch/raymarch_engine.cc
    engines/mesh/mesh_engine.cc
    overlay/overlay.cc
  USES
    gpu
    scene
    sdf
    base
)

# The ray march fragment shader: the shared SDF formulas first, then the shader itself.
sdfe_embed_text(sdfe_draw raymarch_fragment_source
  ${PROJECT_SOURCE_DIR}/src/sdf/glsl/sdf_library.glsl
  engines/raymarch/shaders/raymarch.frag.glsl
)
