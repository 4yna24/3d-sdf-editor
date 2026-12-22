#pragma once

/* Shared inside editors/space_view3d only. */

#include "editors/space_view3d/camera.hh"
#include "wm/screen.hh"

namespace editors::view3d {

/** The camera of the 3D Viewport shown in `area`, or null when it shows another editor. */
ViewportCamera *viewport_camera(wm::Area *area);

/** "view3d.fly": fly mode, in view3d_fly.cc. */
void register_fly_operator();
/** "view3d.orbit", "view3d.pan", "view3d.zoom", "view3d.view_selected" and their mouse keys,
 * in view3d_navigate.cc. */
void register_navigate_operators();
/** "view3d.select": click to select, in view3d_select.cc. */
void register_select_operator();

}  // namespace editors::view3d
