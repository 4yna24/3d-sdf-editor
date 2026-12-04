#pragma once

#include "scene/scene.hh"
#include "sdf/sdf.hh"

namespace scene {

/** The visible SDF objects with their modifiers, as steps for a small stack calculator
 * (sdf::Program), for the ray marcher, the mesher and picking. Objects used by a Boolean
 * modifier are only drawn through it.
 * TODO(roadmap 5): cache it and rebuild only objects whose version changed. */
sdf::Program sdf_program(const Scene &scene);

}  // namespace scene
