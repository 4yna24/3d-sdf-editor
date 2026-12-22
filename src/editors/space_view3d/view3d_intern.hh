#pragma once

/* Shared inside editors/space_view3d only. */

#include "editors/space_view3d/space_view3d.hh"
#include "scene/scene.hh"

namespace editors::view3d {

/** What the active tool's gizmo shows. Bits; the Transform tool has all three. */
enum GizmoPart : int { GIZMO_MOVE = 1, GIZMO_ROTATE = 2, GIZMO_SCALE = 4 };

/** The gizmo parts of the active tool of the viewport in `area`. 0 = none (Select tool). */
int viewport_gizmo_parts(wm::Area *area);

/** Gizmo drawing and its operator "view3d.gizmo", in view3d_gizmo.cc. */
void draw_gizmo(const scene::Scene &scene,
                const ViewportCamera &camera,
                const base::Rect &rect,
                int parts);
void register_gizmo_operator();

/** "view3d.fly": fly mode, in view3d_fly.cc. */
void register_fly_operator();
/** "view3d.orbit", "view3d.pan", "view3d.zoom", "view3d.view_selected" and their mouse keys,
 * in view3d_navigate.cc. */
void register_navigate_operators();
/** "view3d.select": click to select, in view3d_select.cc. */
void register_select_operator();

}  // namespace editors::view3d
