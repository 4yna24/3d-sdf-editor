#pragma once

#include "scene/scene.hh"
#include "sdf/sdf.hh"

namespace scene {

/** The visible SDF objects with their modifiers, as steps for a small stack calculator
 * (sdf::Program), for the ray marcher, the mesher and picking. One OUTPUT per visible object.
 * Objects used by a Boolean modifier are drawn too (unless hidden), as in Blender.
 * TODO(roadmap 5): cache it and rebuild only objects whose version changed. */
sdf::Program sdf_program(const Scene &scene);

}  // namespace scene
