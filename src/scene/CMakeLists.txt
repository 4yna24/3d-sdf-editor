# The data: document, scene, objects, shape types. No UI, no OpenGL.
sdfe_add_module(scene
  SOURCES
    intern/scene.cc
    intern/document.cc
    intern/shape_type.cc
    intern/sdf_program.cc
    intern/scene_props.cc
    intern/modifier_type.cc
    intern/object_modifier.cc
    modifiers/boolean.cc
    modifiers/solidify.cc
    modifiers/round.cc
    shapes/sphere.cc
    shapes/box.cc
    shapes/round_box.cc
    shapes/box_frame.cc
    shapes/ellipsoid.cc
    shapes/cylinder.cc
    shapes/cone.cc
    shapes/round_cone.cc
    shapes/capsule.cc
    shapes/torus.cc
    shapes/capped_torus.cc
    shapes/link.cc
    shapes/hex_prism.cc
    shapes/tri_prism.cc
    shapes/octahedron.cc
    shapes/pyramid.cc
    shapes/cut_sphere.cc
    shapes/hollow_sphere.cc
  USES
    sdf
    props
    base
)

sdfe_add_tests(scene SOURCES tests/test_scene.cc)
