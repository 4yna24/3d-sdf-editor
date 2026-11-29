// SDF formulas, shared by the GPU (GLSL 3.30) and the CPU (C++ with GLM, see intern/sdf.cc).
//
// Rules so this file compiles as both:
//  - only use names that exist in GLSL and in GLM: vec3, length, abs, min, max, ...
//  - write float numbers with an f: 0.0f (GLSL 3.30 accepts it too).
//  - no #include, no #version: the shader code puts this file after its own #version line.
//
// Formulas from Inigo Quilez, https://iquilezles.org/articles/distfunctions/

// Primitive types. The numbers must match sdf::PrimType in sdf.hh (checked in intern/sdf.cc).
const int PRIM_SPHERE = 0;
const int PRIM_BOX = 1;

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

// The distance to one primitive in its own space. `a` holds params[0..3], `b` params[4..7]
// (see scene/shapes/ for what each number means). Used by the CPU and by the ray march shader,
// so both always see the same shape.
float sd_primitive(int type, vec3 p, vec4 a, vec4 b)
{
  switch (type) {
    case PRIM_SPHERE:
      return sd_sphere(p, a.x);
    case PRIM_BOX:
      // The params are the full size; the formula wants half of it.
      return sd_box(p, vec3(a.x, a.y, a.z) * 0.5f);
  }
  return 1e10f + b.x * 0.0f;  // `b` is for shapes with more than 4 numbers (torus, cone, ...).
}

// TODO(later): combine operators (smooth union, subtract, intersect), more shapes (torus, cone).
