// SDF formulas, shared by the GPU (GLSL 3.30) and the CPU (C++ with GLM, see intern/sdf.cc).
//
// Rules so this file compiles as both:
//  - only use names that exist in GLSL and in GLM: vec3, length, abs, min, max, ...
//  - no swizzles (p.xz, p.zyx): GLM does not have them. Write vec2(p.x, p.z).
//  - write float numbers with an f: 0.0f (GLSL 3.30 accepts it too).
//  - no #include, no #version: the shader code puts this file after its own #version line.
//
// Formulas from Inigo Quilez, https://iquilezles.org/articles/distfunctions/
// His formulas have Y up; ours has Z up (as Blender). sd_primitive() turns the point so that
// round shapes (cylinder, cone, ...) stand on the ground. The comment above each formula
// says which axis is its "up".

// Primitive types. The numbers must match sdf::PrimType in sdf.hh (checked in intern/sdf.cc).
const int PRIM_SPHERE = 0;
const int PRIM_BOX = 1;
const int PRIM_ROUND_BOX = 2;
const int PRIM_BOX_FRAME = 3;
const int PRIM_TORUS = 4;
const int PRIM_CAPPED_TORUS = 5;
const int PRIM_LINK = 6;
const int PRIM_CYLINDER = 7;
const int PRIM_CONE = 8;
const int PRIM_ROUND_CONE = 9;
const int PRIM_CAPSULE = 10;
const int PRIM_HEX_PRISM = 11;
const int PRIM_TRI_PRISM = 12;
const int PRIM_OCTAHEDRON = 13;
const int PRIM_PYRAMID = 14;
const int PRIM_ELLIPSOID = 15;
const int PRIM_CUT_SPHERE = 16;
const int PRIM_HOLLOW_SPHERE = 17;

float dot2(vec2 v)
{
  return dot(v, v);
}

// Sphere at the origin.
float sd_sphere(vec3 p, float radius)
{
  return length(p) - radius;
}

// Box at the origin. `half_size` is half its width, height and depth.
float sd_box(vec3 p, vec3 half_size)
{
  vec3 q = abs(p) - half_size;
  return length(max(q, vec3(0.0f))) + min(max(q.x, max(q.y, q.z)), 0.0f);
}

// Box with rounded edges. `r` is the edge radius; the box stays `half_size` big.
float sd_round_box(vec3 p, vec3 half_size, float r)
{
  r = min(r, min(half_size.x, min(half_size.y, half_size.z)));
  vec3 q = abs(p) - half_size + vec3(r);
  return length(max(q, vec3(0.0f))) + min(max(q.x, max(q.y, q.z)), 0.0f) - r;
}

// Only the 12 edges of a box, each `e` thick.
float sd_box_frame(vec3 p, vec3 half_size, float e)
{
  p = abs(p) - half_size;
  vec3 q = abs(p + vec3(e)) - vec3(e);
  return min(min(length(max(vec3(p.x, q.y, q.z), vec3(0.0f))) + min(max(p.x, max(q.y, q.z)), 0.0f),
                 length(max(vec3(q.x, p.y, q.z), vec3(0.0f))) + min(max(q.x, max(p.y, q.z)), 0.0f)),
             length(max(vec3(q.x, q.y, p.z), vec3(0.0f))) + min(max(q.x, max(q.y, p.z)), 0.0f));
}

// Y up: the ring lies in the XZ plane.
float sd_torus(vec3 p, float major, float minor)
{
  vec2 q = vec2(length(vec2(p.x, p.z)) - major, p.y);
  return length(q) - minor;
}

// Z up: a torus in the XY plane, cut open. `angle` is half the part that is kept (π = whole).
float sd_capped_torus(vec3 p, float angle, float major, float minor)
{
  vec2 sc = vec2(sin(angle), cos(angle));
  p.x = abs(p.x);
  vec2 xy = vec2(p.x, p.y);
  float k = (sc.y * p.x > sc.x * p.y) ? dot(xy, sc) : length(xy);
  return sqrt(max(dot(p, p) + major * major - 2.0f * major * k, 0.0f)) - minor;
}

// Y up: a chain link, its straight part `half_length` long each way along Y.
float sd_link(vec3 p, float half_length, float major, float minor)
{
  vec3 q = vec3(p.x, max(abs(p.y) - half_length, 0.0f), p.z);
  return length(vec2(length(vec2(q.x, q.y)) - major, q.z)) - minor;
}

// Y up.
float sd_cylinder(vec3 p, float radius, float half_height)
{
  vec2 d = abs(vec2(length(vec2(p.x, p.z)), p.y)) - vec2(radius, half_height);
  return min(max(d.x, d.y), 0.0f) + length(max(d, vec2(0.0f)));
}

// Y up. Radius `r1` at the bottom, `r2` at the top (0 = a point).
float sd_capped_cone(vec3 p, float half_height, float r1, float r2)
{
  vec2 q = vec2(length(vec2(p.x, p.z)), p.y);
  vec2 k1 = vec2(r2, half_height);
  vec2 k2 = vec2(r2 - r1, 2.0f * half_height);
  vec2 ca = vec2(q.x - min(q.x, (q.y < 0.0f) ? r1 : r2), abs(q.y) - half_height);
  vec2 cb = q - k1 + k2 * clamp(dot(k1 - q, k2) / dot2(k2), 0.0f, 1.0f);
  float s = (cb.x < 0.0f && ca.y < 0.0f) ? -1.0f : 1.0f;
  return s * sqrt(min(dot2(ca), dot2(cb)));
}

// Y up. Two spheres (`r1` at y = 0, `r2` at y = h) joined smoothly.
float sd_round_cone(vec3 p, float r1, float r2, float h)
{
  vec2 q = vec2(length(vec2(p.x, p.z)), p.y);
  if (h <= abs(r1 - r2)) {
    // One sphere holds the other: the formula below has no answer, the bigger sphere is it.
    return min(length(q) - r1, length(q - vec2(0.0f, h)) - r2);
  }
  float b = (r1 - r2) / h;
  float a = sqrt(1.0f - b * b);
  float k = dot(q, vec2(-b, a));
  if (k < 0.0f) {
    return length(q) - r1;
  }
  if (k > a * h) {
    return length(q - vec2(0.0f, h)) - r2;
  }
  return dot(q, vec2(a, b)) - r1;
}

// Y up. A line from y = 0 to y = h, made `r` thick.
float sd_vertical_capsule(vec3 p, float h, float r)
{
  p.y -= clamp(p.y, 0.0f, h);
  return length(p) - r;
}

// Z up: the hexagon is in the XY plane. `radius` = centre to the middle of a side.
float sd_hex_prism(vec3 p, float radius, float half_height)
{
  const vec3 k = vec3(-0.8660254f, 0.5f, 0.57735f);
  p = abs(p);
  float t = 2.0f * min(k.x * p.x + k.y * p.y, 0.0f);
  p.x -= t * k.x;
  p.y -= t * k.y;
  vec2 d = vec2(length(vec2(p.x, p.y) - vec2(clamp(p.x, -k.z * radius, k.z * radius), radius)) *
                    sign(p.y - radius),
                p.z - half_height);
  return min(max(d.x, d.y), 0.0f) + length(max(d, vec2(0.0f)));
}

// Z up: the triangle is in the XY plane. Not exact outside, but never too big.
float sd_tri_prism(vec3 p, float size, float half_height)
{
  vec3 q = abs(p);
  return max(q.z - half_height, max(q.x * 0.866025f + p.y * 0.5f, -p.y) - size * 0.5f);
}

// Corners at ±s on each axis.
float sd_octahedron(vec3 p, float s)
{
  p = abs(p);
  float m = p.x + p.y + p.z - s;
  vec3 q;
  if (3.0f * p.x < m) {
    q = p;
  }
  else if (3.0f * p.y < m) {
    q = vec3(p.y, p.z, p.x);
  }
  else if (3.0f * p.z < m) {
    q = vec3(p.z, p.x, p.y);
  }
  else {
    return m * 0.57735027f;
  }
  float k = clamp(0.5f * (q.z - q.y + s), 0.0f, s);
  return length(vec3(q.x, q.y - s + k, q.z - k));
}

// Y up. Square base 1 x 1 at y = 0, tip at y = h.
float sd_pyramid(vec3 p, float h)
{
  float m2 = h * h + 0.25f;
  vec2 xz = abs(vec2(p.x, p.z));
  if (xz.y > xz.x) {
    xz = vec2(xz.y, xz.x);
  }
  xz -= vec2(0.5f);
  vec3 q = vec3(xz.y, h * p.y - 0.5f * xz.x, h * xz.x + 0.5f * p.y);
  float s = max(-q.x, 0.0f);
  float t = clamp((q.y - 0.5f * xz.y) / (m2 + 0.25f), 0.0f, 1.0f);
  float a = m2 * (q.x + s) * (q.x + s) + q.y * q.y;
  float b = m2 * (q.x + 0.5f * t) * (q.x + 0.5f * t) + (q.y - m2 * t) * (q.y - m2 * t);
  float d2 = min(q.y, -q.x * m2 - q.y * 0.5f) > 0.0f ? 0.0f : min(a, b);
  return sqrt((d2 + q.z * q.z) / m2) * sign(max(q.z, -p.y));
}

// `r` = the radius on each axis. A close guess, not exact (an exact one is very slow).
// Exactly at the centre it gives 0, not a negative number; that does not matter for drawing.
float sd_ellipsoid(vec3 p, vec3 r)
{
  float k0 = length(p / r);
  float k1 = length(p / (r * r));
  return k0 * (k0 - 1.0f) / max(k1, 1e-10f);
}

// Y up. A sphere with everything below y = h cut off: a dome with a flat bottom.
float sd_cut_sphere(vec3 p, float r, float h)
{
  h = clamp(h, -0.999f * r, 0.999f * r);
  float w = sqrt(r * r - h * h);
  vec2 q = vec2(length(vec2(p.x, p.z)), p.y);
  float s = max((h - r) * q.x * q.x + w * w * (h + r - 2.0f * q.y), h * q.x - w * q.y);
  return (s < 0.0f) ? length(q) - r : (q.x < w) ? h - q.y : length(q - vec2(w, h));
}

// Y up. A bowl: a sphere shell `t` thick with the top cut off at y = h.
float sd_hollow_sphere(vec3 p, float r, float h, float t)
{
  h = clamp(h, -r, r);
  float w = sqrt(r * r - h * h);
  vec2 q = vec2(length(vec2(p.x, p.z)), p.y);
  return ((h * q.x < w * q.y) ? length(q - vec2(w, h)) : abs(length(q) - r)) - t;
}

// The distance to one primitive in its own space. `a` holds params[0..3], `b` params[4..7]
// (see scene/shapes/ for what each number means). Used by the CPU and by the ray march shader,
// so both always see the same shape.
//
// Sizes in params are what the user sees: full sizes and heights. The formulas often want half.
// Every shape is centred on its origin, as in Blender.
float sd_primitive(int type, vec3 p, vec4 a, vec4 b)
{
  // The same point with Y up, for the formulas written that way. (x, z, y): a mirror image,
  // which does not matter for these shapes, they are all symmetric.
  vec3 py = vec3(p.x, p.z, p.y);
  switch (type) {
    case PRIM_SPHERE:
      return sd_sphere(p, a.x);
    case PRIM_BOX:
      return sd_box(p, vec3(a.x, a.y, a.z) * 0.5f);
    case PRIM_ROUND_BOX:
      return sd_round_box(p, vec3(a.x, a.y, a.z) * 0.5f, a.w);
    case PRIM_BOX_FRAME:
      return sd_box_frame(p, vec3(a.x, a.y, a.z) * 0.5f, a.w);
    case PRIM_TORUS:
      return sd_torus(py, a.x, a.y);
    case PRIM_CAPPED_TORUS:
      return sd_capped_torus(p, a.z, a.x, a.y);
    case PRIM_LINK:
      return sd_link(py, a.x * 0.5f, a.y, a.z);
    case PRIM_CYLINDER:
      return sd_cylinder(py, a.x, a.y * 0.5f);
    case PRIM_CONE:
      return sd_capped_cone(py, a.x * 0.5f, a.y, a.z);
    case PRIM_ROUND_CONE:
      py.y += a.z * 0.5f;
      return sd_round_cone(py, a.x, a.y, a.z);
    case PRIM_CAPSULE:
      py.y += a.x * 0.5f;
      return sd_vertical_capsule(py, a.x, a.y);
    case PRIM_HEX_PRISM:
      return sd_hex_prism(p, a.x, a.y * 0.5f);
    case PRIM_TRI_PRISM:
      return sd_tri_prism(p, a.x, a.y * 0.5f);
    case PRIM_OCTAHEDRON:
      return sd_octahedron(p, a.x);
    case PRIM_PYRAMID:
      // The formula has a base of 1: shrink the point by the base, grow the distance back.
      py.y += a.y * 0.5f;
      return sd_pyramid(py / a.x, a.y / a.x) * a.x;
    case PRIM_ELLIPSOID:
      return sd_ellipsoid(p, vec3(a.x, a.y, a.z));
    case PRIM_CUT_SPHERE:
      return sd_cut_sphere(py, a.x, a.y);
    case PRIM_HOLLOW_SPHERE:
      return sd_hollow_sphere(py, a.x, a.y, a.z);
  }
  return 1e10f + b.x * 0.0f;  // `b` is for shapes with more than 4 numbers.
}

// ---------------------------------------------------------------------------------------------
// Combining shapes: the Boolean modifier. A program is a list of steps (OP_*), see sdf/sdf.hh.
// The numbers must match sdf::OpCode.

const int OP_PRIM = 0;
const int OP_UNION = 1;
const int OP_SUBTRACT = 2;
const int OP_INTERSECT = 3;
const int OP_ROUND = 4;
const int OP_SHELL = 5;
const int OP_OUTPUT = 6;

// Smooth minimum (Inigo Quilez, "smooth minimum", quadratic). `blend` is about how wide the
// smooth joint is, in metres; 0 = a sharp min. Returns (distance, how much of b's colour to use).
vec2 smooth_min(float a, float b, float blend)
{
  if (blend <= 0.0f) {
    return (a < b) ? vec2(a, 0.0f) : vec2(b, 1.0f);
  }
  float k = blend * 0.25f;
  float h = 1.0f - min(abs(a - b) / (4.0f * k), 1.0f);
  float w = h * h;
  float m = w * 0.5f;
  float s = w * k;
  return (a < b) ? vec2(a - s, m) : vec2(b - s, 1.0f - m);
}

vec2 smooth_max(float a, float b, float blend)
{
  vec2 r = smooth_min(-a, -b, blend);
  return vec2(-r.x, r.y);
}

// Two distances joined by OP_UNION / OP_SUBTRACT / OP_INTERSECT.
// Returns (distance, how much of b's colour to use). A cut takes the cutter's colour on the cut
// face, as Blender's Boolean takes the cutter's material.
vec2 combine(int op, float a, float b, float blend)
{
  if (op == OP_SUBTRACT) {
    return smooth_max(a, -b, blend);
  }
  if (op == OP_INTERSECT) {
    return smooth_max(a, b, blend);
  }
  return smooth_min(a, b, blend);
}
