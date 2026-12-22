#pragma once

/* The SDF program: a flat list of primitives that the CPU and the GPU both evaluate.
 * See ai/rendering.md, "The SDF program". */

#include <cstdint>
#include <span>
#include <vector>

#include "base/math.hh"

namespace sdf {

/** Primitive types. The numbers must match the formulas in glsl/sdf_library.glsl. */
enum PrimType : int {
  PRIM_SPHERE = 0,
  PRIM_BOX = 1,
  PRIM_ROUND_BOX = 2,
  PRIM_BOX_FRAME = 3,
  PRIM_TORUS = 4,
  PRIM_CAPPED_TORUS = 5,
  PRIM_LINK = 6,
  PRIM_CYLINDER = 7,
  PRIM_CONE = 8,
  PRIM_ROUND_CONE = 9,
  PRIM_CAPSULE = 10,
  PRIM_HEX_PRISM = 11,
  PRIM_TRI_PRISM = 12,
  PRIM_OCTAHEDRON = 13,
  PRIM_PYRAMID = 14,
  PRIM_ELLIPSOID = 15,
  PRIM_CUT_SPHERE = 16,
  PRIM_HOLLOW_SPHERE = 17,
};

/** The steps of a program. The numbers must match OP_* in glsl/sdf_library.glsl.
 * A program runs like a calculator with a stack: PRIM pushes a distance, UNION pops two and
 * pushes one, OUTPUT pops the finished object. See ai/rendering.md, "The SDF program". */
enum OpCode : int {
  OP_PRIM = 0,      /* push the distance to prims[index] */
  OP_UNION = 1,     /* pop b, a; push a ∪ b, smoothed by `value` (blend, 0 = sharp) */
  OP_SUBTRACT = 2,  /* pop b, a; push a − b */
  OP_INTERSECT = 3, /* pop b, a; push a ∩ b */
  OP_ROUND = 4,     /* top grows by `value`: round edges */
  OP_SHELL = 5,     /* top becomes a shell `value` thick */
  OP_OUTPUT = 6,    /* pop: one finished object, `index` = its object id */
};

/** How deep the stack may get. Each nested boolean needs one more. */
inline constexpr int MAX_STACK = 8;

/** One leaf of the program: one shape with its transform. Kept plain so it can be uploaded to
 * the GPU as is. */
struct Primitive {
  int type = PRIM_SPHERE;
  uint32_t object_id = 0;
  float params[8] = {};
  base::mat4 inverse_transform{1.0f};
  float distance_scale = 1.0f; /* Object-space distance → world distance. See scene::sdf_program. */
  base::vec4 color{0.8f, 0.8f, 0.8f, 1.0f};
};

struct Instruction {
  int op = OP_PRIM;
  int index = 0;     /* OP_PRIM: index in `prims`. OP_OUTPUT: the object id. */
  float value = 0.0f; /* Blend, radius or thickness. */
};

struct Program {
  std::vector<Primitive> prims;
  std::vector<Instruction> code;

  /** A shape on its own: PRIM, OUTPUT. Handy for tests. */
  void add_shape(const Primitive &prim)
  {
    code.push_back({OP_PRIM, int(prims.size()), 0.0f});
    code.push_back({OP_OUTPUT, int(prim.object_id), 0.0f});
    prims.push_back(prim);
  }
};

/** What the nearest surface is. */
struct Hit {
  float distance = 1e10f;
  base::vec3 color{0.0f};
  uint32_t object_id = 0; /* 0 = nothing */
};

/** Run the program at `p` (world space). */
Hit evaluate(const Program &program, base::vec3 p);
/** Run only some of the steps (whole objects, each ending with OUTPUT). Picking uses it to
 * measure one object at a time. */
Hit evaluate(const Program &program, std::span<const Instruction> code, base::vec3 p);

/** Distance from `p` (world space) to the nearest surface of the program. */
float distance(const Program &program, base::vec3 p);

}  // namespace sdf
