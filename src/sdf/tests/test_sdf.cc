#include <doctest/doctest.h>

#include <vector>

#include "sdf/raycast.hh"
#include "sdf/sdf.hh"

TEST_CASE("Sphere distance")
{
  sdf::Program prog;
  sdf::Primitive s;
  s.type = sdf::PRIM_SPHERE;
  s.params[0] = 1.0f;
  prog.add_shape(s);

  CHECK(sdf::distance(prog, {0, 0, 0}) == doctest::Approx(-1.0f));
  CHECK(sdf::distance(prog, {3, 0, 0}) == doctest::Approx(2.0f));
}

TEST_CASE("Box distance")
{
  sdf::Program prog;
  sdf::Primitive b;
  b.type = sdf::PRIM_BOX;
  b.params[0] = b.params[1] = b.params[2] = 2.0f; /* size 2 → faces at ±1 */
  prog.add_shape(b);

  CHECK(sdf::distance(prog, {2, 0, 0}) == doctest::Approx(1.0f));
}

TEST_CASE("Empty program is far away")
{
  CHECK(sdf::distance({}, {0, 0, 0}) > 1e9f);
}

static float shape_distance(int type, const std::vector<float> &params, base::vec3 p)
{
  sdf::Program prog;
  sdf::Primitive prim;
  prim.type = type;
  int i = 0;
  for (const float v : params) {
    prim.params[i++] = v;
  }
  prog.add_shape(prim);
  return sdf::distance(prog, p);
}

TEST_CASE("Every shape: inside at its centre, outside far away")
{
  /* Default-like numbers for each shape (see scene/shapes/). Shapes with a hole in the middle
   * (torus, link, frame, bowl) are tested on their surface instead. */
  struct Case {
    int type;
    std::vector<float> params;
  };
  const Case solid[] = {
      {sdf::PRIM_SPHERE, {1}},
      {sdf::PRIM_BOX, {2, 2, 2}},
      {sdf::PRIM_ROUND_BOX, {2, 2, 2, 0.2f}},
      {sdf::PRIM_ELLIPSOID, {1.5f, 1, 0.75f}},
      {sdf::PRIM_CYLINDER, {1, 2}},
      {sdf::PRIM_CONE, {2, 1, 0}},
      {sdf::PRIM_ROUND_CONE, {1, 0.5f, 2}},
      {sdf::PRIM_CAPSULE, {2, 0.5f}},
      {sdf::PRIM_HEX_PRISM, {1, 1}},
      {sdf::PRIM_TRI_PRISM, {2, 1}},
      {sdf::PRIM_OCTAHEDRON, {1}},
      {sdf::PRIM_PYRAMID, {2, 2}},
      {sdf::PRIM_CUT_SPHERE, {1, -0.5f}},
  };
  for (const Case &c : solid) {
    CAPTURE(c.type);
    /* Just off the centre: the ellipsoid's formula gives exactly 0 at the centre itself. */
    CHECK(shape_distance(c.type, c.params, {0.01f, 0.01f, 0.01f}) < 0.0f);
    const float far = shape_distance(c.type, c.params, {20, 20, 20});
    CHECK(far > 10.0f);
    CHECK(far < 40.0f);
  }
}

TEST_CASE("Shapes stand on Z, as in Blender")
{
  /* Cylinder radius 1, height 4: reaches z = ±2, but only x = ±1. */
  CHECK(shape_distance(sdf::PRIM_CYLINDER, {1, 4}, {0, 0, 1.5f}) < 0.0f);
  CHECK(shape_distance(sdf::PRIM_CYLINDER, {1, 4}, {1.5f, 0, 0}) == doctest::Approx(0.5f));
  CHECK(shape_distance(sdf::PRIM_CYLINDER, {1, 4}, {0, 0, 3}) == doctest::Approx(1.0f));

  /* Torus lies flat: the ring is in the XY plane. */
  CHECK(shape_distance(sdf::PRIM_TORUS, {1, 0.25f}, {1, 0, 0}) == doctest::Approx(-0.25f));
  CHECK(shape_distance(sdf::PRIM_TORUS, {1, 0.25f}, {0, 1, 0}) == doctest::Approx(-0.25f));
  CHECK(shape_distance(sdf::PRIM_TORUS, {1, 0.25f}, {0, 0, 1}) > 0.0f);

  /* Cut sphere: a dome, the part below the cut is gone. */
  CHECK(shape_distance(sdf::PRIM_CUT_SPHERE, {1, -0.5f}, {0, 0, 0.9f}) < 0.0f);
  CHECK(shape_distance(sdf::PRIM_CUT_SPHERE, {1, -0.5f}, {0, 0, -0.9f}) > 0.0f);

  /* Cone: wide at the bottom, a point at the top. */
  CHECK(shape_distance(sdf::PRIM_CONE, {2, 1, 0}, {0.9f, 0, -0.95f}) < 0.0f);
  CHECK(shape_distance(sdf::PRIM_CONE, {2, 1, 0}, {0.9f, 0, 0.95f}) > 0.0f);
}

TEST_CASE("Shapes with a hole")
{
  /* Box frame: the middle is empty, an edge is solid. */
  CHECK(shape_distance(sdf::PRIM_BOX_FRAME, {2, 2, 2, 0.1f}, {0, 0, 0}) > 0.0f);
  CHECK(shape_distance(sdf::PRIM_BOX_FRAME, {2, 2, 2, 0.1f}, {0.95f, 0.95f, 0}) < 0.0f);
  /* Link: empty middle, solid ring. */
  CHECK(shape_distance(sdf::PRIM_LINK, {1, 0.5f, 0.15f}, {0, 0, 0}) > 0.0f);
  /* Hollow sphere: empty middle, thin shell. */
  CHECK(shape_distance(sdf::PRIM_HOLLOW_SPHERE, {1, 0.5f, 0.05f}, {0, 0, 0}) > 0.0f);
  CHECK(shape_distance(sdf::PRIM_HOLLOW_SPHERE, {1, 0.5f, 0.05f}, {0, 0, -1}) < 0.0f);
  /* Capped torus with 180°: a whole torus. */
  CHECK(shape_distance(sdf::PRIM_CAPPED_TORUS, {1, 0.25f, 3.14159265f}, {0, -1, 0}) ==
        doctest::Approx(-0.25f));
}

/* Two unit spheres, at x = 0 (red) and x = 1.5 (blue), joined by `op`. */
static sdf::Program two_spheres(sdf::OpCode op, float blend)
{
  sdf::Program prog;
  sdf::Primitive a;
  a.params[0] = 1.0f;
  a.color = {1, 0, 0, 1};
  sdf::Primitive b = a;
  b.inverse_transform = glm::translate(base::mat4(1.0f), base::vec3(-1.5f, 0, 0));
  b.color = {0, 0, 1, 1};
  prog.prims = {a, b};
  prog.code = {{sdf::OP_PRIM, 0, 0}, {sdf::OP_PRIM, 1, 0}, {op, 0, blend}, {sdf::OP_OUTPUT, 7, 0}};
  return prog;
}

TEST_CASE("Booleans: union, difference, intersect")
{
  const base::vec3 left{-0.5f, 0, 0}, middle{0.75f, 0, 0}, right{2.0f, 0, 0};

  const sdf::Program u = two_spheres(sdf::OP_UNION, 0.0f);
  CHECK(sdf::distance(u, left) < 0.0f);
  CHECK(sdf::distance(u, right) < 0.0f);
  CHECK(sdf::evaluate(u, left).object_id == 7);
  /* The colour is the nearer shape's. */
  CHECK(sdf::evaluate(u, right).color.b == doctest::Approx(1.0f));

  const sdf::Program d = two_spheres(sdf::OP_SUBTRACT, 0.0f);
  CHECK(sdf::distance(d, left) < 0.0f);
  CHECK(sdf::distance(d, middle) > 0.0f); /* in both: cut away */
  CHECK(sdf::distance(d, right) > 0.0f);

  const sdf::Program i = two_spheres(sdf::OP_INTERSECT, 0.0f);
  CHECK(sdf::distance(i, left) > 0.0f);
  CHECK(sdf::distance(i, middle) < 0.0f);
  CHECK(sdf::distance(i, right) > 0.0f);
}

TEST_CASE("Blend makes a smooth joint")
{
  /* Above the gap between the spheres: outside with a sharp union, inside with a wide blend. */
  const base::vec3 above_gap{0.75f, 0, 0.75f};
  CHECK(sdf::distance(two_spheres(sdf::OP_UNION, 0.0f), above_gap) > 0.0f);
  const float smooth = sdf::distance(two_spheres(sdf::OP_UNION, 1.0f), above_gap);
  CHECK(smooth < sdf::distance(two_spheres(sdf::OP_UNION, 0.0f), above_gap));
  /* Far from the joint, the blend changes nothing. */
  CHECK(sdf::distance(two_spheres(sdf::OP_UNION, 0.5f), {-3, 0, 0}) == doctest::Approx(2.0f));
  /* In the joint, the colours mix. */
  const base::vec3 c = sdf::evaluate(two_spheres(sdf::OP_UNION, 1.0f), {0.75f, 0, 0}).color;
  CHECK(c.r > 0.1f);
  CHECK(c.b > 0.1f);
}

TEST_CASE("Round and shell")
{
  sdf::Program prog;
  sdf::Primitive s;
  s.params[0] = 1.0f;
  prog.prims = {s};
  prog.code = {{sdf::OP_PRIM, 0, 0}, {sdf::OP_ROUND, 0, 0.5f}, {sdf::OP_OUTPUT, 1, 0}};
  CHECK(sdf::distance(prog, {3, 0, 0}) == doctest::Approx(1.5f));
  prog.code[1] = {sdf::OP_SHELL, 0, 0.1f};
  CHECK(sdf::distance(prog, {0, 0, 0}) == doctest::Approx(0.9f)); /* hollow inside */
  CHECK(sdf::distance(prog, {1, 0, 0}) == doctest::Approx(-0.1f));
}

TEST_CASE("Raycast finds every object on the ray, nearest first")
{
  /* Two unit spheres on the X axis, at x = 3 (object 1) and x = 6 (object 2). */
  sdf::Program prog;
  for (const float x : {6.0f, 3.0f}) {
    sdf::Primitive s;
    s.params[0] = 1.0f;
    s.object_id = x > 4.0f ? 2 : 1;
    s.inverse_transform = glm::translate(base::mat4(1.0f), {-x, 0.0f, 0.0f});
    prog.add_shape(s);
  }
  const std::vector<sdf::RayHit> hits = sdf::raycast_all(prog, {0, 0, 0}, {1, 0, 0});
  REQUIRE(hits.size() == 2);
  CHECK(hits[0].object_id == 1);
  CHECK(hits[0].distance == doctest::Approx(2.0f).epsilon(0.01));
  CHECK(hits[1].object_id == 2);
  CHECK(hits[1].distance == doctest::Approx(5.0f).epsilon(0.01));

  CHECK(sdf::raycast_all(prog, {0, 0, 0}, {0, 1, 0}).empty());
}
