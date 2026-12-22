#pragma once

#include "editors/space_view3d/camera.hh"
#include "wm/screen.hh"

namespace editors::view3d {

/** The 3D Viewport editor, its header menus, toolbar, keymap and operators. */
void register_type();

/** The camera of the 3D Viewport shown in `area`, or null when it shows another editor.
 * Operators outside this folder (transform) use it. */
ViewportCamera *viewport_camera(wm::Area *area);

}  // namespace editors::view3d
