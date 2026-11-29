#pragma once

/* Shared inside editors/space_view3d only. */

#include "editors/space_view3d/camera.hh"
#include "wm/screen.hh"

namespace editors::view3d {

/** The camera of the 3D Viewport shown in `area`, or null when it shows another editor. */
ViewportCamera *viewport_camera(wm::Area *area);

/** "view3d.fly": fly mode, in view3d_fly.cc. */
void register_fly_operator();

}  // namespace editors::view3d
