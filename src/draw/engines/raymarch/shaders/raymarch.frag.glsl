// Ray march fragment shader: one ray per pixel through the SDF program.
//
// Not a complete file: raymarch_engine.cc puts "#version", "#define MAX_PRIMITIVES / MAX_CODE /
// MAX_STACK" and
// sdf/glsl/sdf_library.glsl (sd_primitive) in front of it. See draw/CMakeLists.txt.
//
// Colors are computed in linear light and turned into screen colors (gamma) at the end.

// One primitive. Same layout as GpuPrimitive in draw/intern/gpu_scene.cc (std140).
struct Primitive {
  mat4 inverse_transform;  // world → object space
  vec4 params0;            // params[0..3]
  vec4 params1;            // params[4..7]
  vec4 color;
  ivec4 info;              // x = type (PRIM_*), y = object id
  vec4 extra;              // x = distance scale (uneven scale, see scene::sdf_program)
};

layout(std140) uniform Primitives
{
  Primitive prims[MAX_PRIMITIVES];
};

// The program's steps: x = OP_*, y = index (prim, or object id for OP_OUTPUT),
// z = the value's float bits (blend, radius, thickness). Same as sdf::Instruction.
// w = OP_OUTPUT only: 0 = not selected, 1 = selected, 2 = active (see draw/intern/gpu_scene.cc).
layout(std140) uniform Code
{
  ivec4 code[MAX_CODE];
};

uniform int code_count;
uniform mat4 inv_view_proj;  // screen → world
uniform vec3 camera_pos;
uniform int has_light;
uniform vec3 light_pos;

in vec2 ndc;  // this pixel, -1..1 on both axes
out vec4 frag_color;

const int MAX_STEPS = 160;
const float MAX_DISTANCE = 1000.0;
const vec3 BACKGROUND = vec3(0.045);
const vec3 GRID_COLOR = vec3(0.16);
const vec3 X_AXIS_COLOR = vec3(0.6, 0.12, 0.15);
const vec3 Y_AXIS_COLOR = vec3(0.25, 0.5, 0.1);
const vec3 SELECTED_COLOR = vec3(0.95, 0.35, 0.02);  // Blender's orange
const vec3 ACTIVE_COLOR = vec3(1.0, 0.65, 0.25);     // lighter, for the active object
// TODO(roadmap 5): an outline instead of a tint, as Blender draws it.

// The distance from p to the nearest shape, and that surface's colour.
// Runs the program like a calculator with a stack, the same as sdf::evaluate() in sdf/intern/sdf.cc.
// Keep the two alike.
float map(vec3 p, out vec3 color, out int object_id)
{
  float stack_d[MAX_STACK];
  vec3 stack_c[MAX_STACK];
  int top = 0;
  float best = 1e10;
  color = vec3(0.0);
  object_id = 0;
  for (int i = 0; i < code_count; i++) {
    ivec4 c = code[i];
    if (c.x == OP_PRIM) {
      Primitive pr = prims[c.y];
      vec3 local = (pr.inverse_transform * vec4(p, 1.0)).xyz;
      stack_d[top] = sd_primitive(pr.info.x, local, pr.params0, pr.params1) * pr.extra.x;
      stack_c[top] = pr.color.rgb;
      top++;
    }
    else if (c.x == OP_ROUND) {
      stack_d[top - 1] -= intBitsToFloat(c.z);
    }
    else if (c.x == OP_SHELL) {
      stack_d[top - 1] = abs(stack_d[top - 1]) - intBitsToFloat(c.z);
    }
    else if (c.x == OP_OUTPUT) {
      top--;
      if (stack_d[top] < best) {
        best = stack_d[top];
        color = stack_c[top];
        object_id = c.y;
        if (c.w != 0) {
          color = mix(color, c.w == 2 ? ACTIVE_COLOR : SELECTED_COLOR, 0.4);
        }
      }
    }
    else {  // UNION, SUBTRACT, INTERSECT
      top--;
      vec2 r = combine(c.x, stack_d[top - 1], stack_d[top], intBitsToFloat(c.z));
      stack_d[top - 1] = r.x;
      stack_c[top - 1] = mix(stack_c[top - 1], stack_c[top], r.y);
    }
  }
  return best;
}

float map(vec3 p)
{
  vec3 unused_color;
  int unused_id;
  return map(p, unused_color, unused_id);
}

// The surface normal: the direction in which the distance grows fastest.
// Four samples in a tetrahedron (Inigo Quilez, "normals for an SDF").
vec3 normal_at(vec3 p)
{
  const float e = 0.0005;
  const vec2 k = vec2(1.0, -1.0);
  return normalize(k.xyy * map(p + k.xyy * e) + k.yyx * map(p + k.yyx * e) +
                   k.yxy * map(p + k.yxy * e) + k.xxx * map(p + k.xxx * e));
}

// 1 on a grid line, 0 between lines. fwidth() keeps lines one pixel wide at any distance.
float grid_lines(vec2 coord, float spacing)
{
  vec2 g = coord / spacing;
  vec2 lines = abs(fract(g - 0.5) - 0.5) / fwidth(g);
  return 1.0 - min(min(lines.x, lines.y), 1.0);
}

float axis_line(float coord)
{
  return 1.0 - min(abs(coord) / fwidth(coord), 1.0);
}

void main()
{
  // The ray of this pixel: from the camera through the pixel on the near plane.
  vec4 near = inv_view_proj * vec4(ndc, -1.0, 1.0);
  vec4 far = inv_view_proj * vec4(ndc, 1.0, 1.0);
  vec3 dir = normalize(far.xyz / far.w - near.xyz / near.w);
  vec3 origin = camera_pos;

  // March: step forward by the distance to the nearest shape; nothing is closer, so it is safe.
  float t = 0.0;
  int hit = -1;
  vec3 hit_color = vec3(0.0);
  for (int i = 0; i < MAX_STEPS && t < MAX_DISTANCE; i++) {
    vec3 c;
    int id;
    float d = map(origin + dir * t, c, id);
    if (d < 0.0005 * max(t, 1.0)) {
      hit = id;
      hit_color = c;
      break;
    }
    t += d;
  }

  vec3 color = BACKGROUND;
  if (hit >= 0) {
    vec3 p = origin + dir * t;
    vec3 n = normal_at(p);
    vec3 to_light = has_light == 1 ? normalize(light_pos - p) : -dir;
    float diffuse = max(dot(n, to_light), 0.0);
    float facing = max(dot(n, -dir), 0.0);  // a little light from the camera, so no side is black
    color = hit_color * (0.04 + 0.75 * diffuse + 0.2 * facing);
  }

  // Ground grid on z = 0, as in Blender: 1 m lines, brighter 10 m lines, red X and green Y axis.
  // Computed for every pixel, because fwidth() needs its neighbours to run the same code.
  float t_floor = abs(dir.z) > 1e-6 ? -origin.z / dir.z : -1.0;
  vec3 floor_p = origin + dir * t_floor;
  float minor = grid_lines(floor_p.xy, 1.0);
  float major = grid_lines(floor_p.xy, 10.0);
  float x_axis = axis_line(floor_p.y);
  float y_axis = axis_line(floor_p.x);
  bool floor_visible = t_floor > 0.0 && (hit < 0 || t_floor < t);
  if (floor_visible) {
    // Fade out far away and when looking along the floor, where lines would flicker.
    float fade = exp(-t_floor * 0.02) * smoothstep(0.0, 0.08, abs(dir.z));
    float strength = hit < 0 ? 1.0 : 0.35;  // fainter over shapes below the floor
    color = mix(color, GRID_COLOR, max(minor * 0.5, major) * fade * strength);
    color = mix(color, X_AXIS_COLOR, x_axis * fade * strength);
    color = mix(color, Y_AXIS_COLOR, y_axis * fade * strength);
  }

  frag_color = vec4(pow(color, vec3(1.0 / 2.2)), 1.0);
}
