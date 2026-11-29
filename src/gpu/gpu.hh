#pragma once

#include "base/math.hh"

namespace gpu {

using GLProc = void (*)();
using GLLoader = GLProc (*)(const char *name);

/** Load the OpenGL functions. Call once, after the first window (and its context) exists. */
bool init(GLLoader loader);

/** For shaders: "#version 330 core". */
const char *glsl_version();

void set_viewport(int x, int y, int width, int height);
void clear(base::vec4 color);

/** Draw one triangle that covers the whole target. The vertex shader makes the corners from
 * gl_VertexID, so no vertex data is needed (see the ray march engine). */
void draw_fullscreen_triangle();

}  // namespace gpu
