#include <doctest/doctest.h>

#include "props/props.hh"

TEST_CASE("StructDesc describes properties")
{
  props::StructDesc desc;
  desc.add_float("radius", "Radius", 1.0f).range(0.001f, 1000.0f);

  const props::PropertyDesc *p = desc.find("radius");
  REQUIRE(p != nullptr);
  CHECK(p->label == "Radius");
  CHECK(p->min == doctest::Approx(0.001f));
  CHECK(std::get<float>(p->default_value) == 1.0f);
  CHECK(desc.find("missing") == nullptr);
}

TEST_CASE("Values get with fallback")
{
  props::Values v;
  v.set("type", std::string("VIEW_3D"));
  CHECK(v.get<std::string>("type") == "VIEW_3D");
  CHECK(v.get<int>("type", 7) == 7); /* wrong type → fallback */
  CHECK(v.get<float>("missing", 2.0f) == 2.0f);
}

namespace {
struct Thing {
  float size = 1.0f;
  base::vec3 offset{0.0f};
};
}  // namespace

TEST_CASE("add_member reads and writes a real field")
{
  props::StructDesc desc;
  desc.add_member(&Thing::size, "size", "Size", props::Type::Float).range(0.0f, 10.0f);
  desc.add_member(&Thing::offset, "offset", "Offset", props::Type::Vec3);

  Thing thing;
  const props::PropertyDesc &size = *desc.find("size");
  CHECK(std::get<float>(size.get(&thing)) == 1.0f);

  size.set(&thing, 4.0f);
  CHECK(thing.size == 4.0f);

  size.set(&thing, std::string("wrong type")); /* ignored */
  CHECK(thing.size == 4.0f);

  desc.find("offset")->set(&thing, base::vec3(1, 2, 3));
  CHECK(thing.offset.y == 2.0f);

  /* Clamping uses the range. */
  CHECK(std::get<float>(props::clamp(size, 50.0f)) == 10.0f);
}
