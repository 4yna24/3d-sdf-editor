#include <doctest/doctest.h>

#include "scene/document.hh"
#include "scene/scene_props.hh"
#include "scene/sdf_program.hh"
#include "scene/shape_type.hh"

TEST_CASE("Default document")
{
  scene::register_shapes();
  scene::Document doc = scene::new_document();

  CHECK(doc.scene.objects.size() == 2);
  CHECK(doc.scene.root.objects.size() == 2);

  /* Only the sphere is an SDF shape; the light is not. */
  sdf::Program prog = scene::sdf_program(doc.scene);
  REQUIRE(prog.prims.size() == 1);
  CHECK(prog.prims[0].params[0] == 1.0f); /* default radius */
  /* The sphere is at z = 1 with radius 1, so the origin is on its surface. */
  CHECK(sdf::distance(prog, {0, 0, 0}) == doctest::Approx(0.0f).epsilon(1e-5));
}

TEST_CASE("Select objects")
{
  scene::register_shapes();
  scene::Document doc = scene::new_document();
  scene::Scene &s = doc.scene;
  scene::Object &box = scene::add_object(s, "Box", scene::new_shape("box"));
  const scene::ObjectId sphere = s.selection.active; /* new_document() selects the sphere */

  /* A plain click: only the clicked object is selected, and it becomes active. */
  scene::select(s, box.id, false);
  CHECK(s.selection.selected.size() == 1);
  CHECK(scene::is_selected(s, box.id));
  CHECK(s.selection.active == box.id);

  /* Shift+click: the others stay selected. */
  scene::select(s, sphere, true);
  CHECK(scene::is_selected(s, box.id));
  CHECK(scene::is_selected(s, sphere));
  CHECK(s.selection.active == sphere);

  /* An id that does not exist changes nothing. */
  scene::select(s, 9999, false);
  CHECK(s.selection.selected.size() == 2);

  scene::deselect_all(s);
  CHECK(s.selection.selected.empty());
  CHECK(s.selection.active == base::NO_ID);
}

TEST_CASE("Remove object")
{
  scene::register_shapes();
  scene::Document doc = scene::new_document();
  const scene::ObjectId id = doc.scene.selection.active;

  CHECK(scene::remove_object(doc.scene, id));
  CHECK(scene::find_object(doc.scene, id) == nullptr);
  CHECK(doc.scene.selection.active == base::NO_ID);
  CHECK_FALSE(scene::remove_object(doc.scene, id));
}

TEST_CASE("Set a property by path")
{
  scene::register_shapes();
  scene::Document doc = scene::new_document();
  scene::Scene &s = doc.scene;
  scene::Object &sphere = *scene::find_object(s, s.selection.active);
  const std::string path = scene::object_path(sphere.id) + "/transform";
  const uint64_t version = sphere.version;

  /* Reading and writing use the same path. */
  CHECK(scene::set_property(s, path + "/location", base::vec3(1, 2, 3)) == sphere.id);
  CHECK(sphere.transform.location == base::vec3(1, 2, 3));
  CHECK(sphere.version == version + 1);

  props::Ref ref = scene::resolve(s, path);
  REQUIRE(ref);
  CHECK(std::get<base::vec3>(ref.desc->find("location")->get(ref.data)).z == 3.0f);

  /* Scale is clamped: 0 has no inverse matrix. */
  scene::set_property(s, path + "/scale", base::vec3(0, 2, 2));
  CHECK(sphere.transform.scale.x > 0.0f);

  /* Wrong paths change nothing. */
  CHECK(scene::set_property(s, "objects/999/transform/location", base::vec3(0)) == base::NO_ID);
  CHECK(scene::set_property(s, path + "/nope", base::vec3(0)) == base::NO_ID);
  CHECK(scene::set_property(s, "objects/abc/transform/location", base::vec3(0)) == base::NO_ID);
  CHECK(sphere.version == version + 2);
}

TEST_CASE("Transform matrix and uneven scale")
{
  /* XYZ Euler: 90° around Z turns the X axis into the Y axis. */
  scene::Transform t;
  t.rotation.z = glm::radians(90.0f);
  const base::vec3 x = base::vec3(scene::matrix(t) * base::vec4(1, 0, 0, 1));
  CHECK(x.x == doctest::Approx(0.0f).epsilon(1e-6));
  CHECK(x.y == doctest::Approx(1.0f));

  /* A unit sphere at the origin scaled (2, 1, 1): really 3 away from (5, 0, 0). */
  scene::register_shapes();
  scene::Scene s;
  scene::Object &ob = scene::add_object(s, "Sphere", scene::new_shape("sphere"));
  ob.transform.scale = {2.0f, 1.0f, 1.0f};
  const float d = sdf::distance(scene::sdf_program(s), {5, 0, 0});
  CHECK(d > 0.0f);
  CHECK(d <= 3.0f); /* never too big, so ray marching is safe */

  /* Even scale stays exact. */
  ob.transform.scale = base::vec3(2.0f);
  CHECK(sdf::distance(scene::sdf_program(s), {5, 0, 0}) == doctest::Approx(3.0f));
}

TEST_CASE("Shape values by path")
{
  scene::register_shapes();
  scene::Document doc = scene::new_document();
  scene::Scene &s = doc.scene;
  const scene::ObjectId sphere = s.selection.active;
  scene::Object &box = scene::add_object(s, "Box", scene::new_shape("box"));

  /* The description comes from the shape's type: a sphere has a radius, a box three sizes. */
  props::Ref ref = scene::resolve(s, scene::object_path(sphere) + "/shape");
  REQUIRE(ref);
  CHECK(ref.desc->props.size() == 1);
  CHECK(std::get<float>(ref.desc->find("radius")->get(ref.data)) == 1.0f);

  /* Writing "size_y" changes params[1] of the box, and nothing else. */
  CHECK(scene::set_property(s, scene::object_path(box.id) + "/shape/size_y", 5.0f) == box.id);
  const auto &params = std::get<scene::SdfShape>(box.data).params;
  CHECK(params[0] == 2.0f);
  CHECK(params[1] == 5.0f);

  /* Clamped by the range from box.cc. */
  scene::set_property(s, scene::object_path(box.id) + "/shape/size_x", -3.0f);
  CHECK(params[0] > 0.0f);

  /* A light has no shape. The light is the object that is not the sphere or the box. */
  for (const auto &[id, ob] : s.objects) {
    if (std::holds_alternative<scene::Light>(ob.data)) {
      CHECK_FALSE(scene::resolve(s, scene::object_path(id) + "/shape"));
    }
  }
}
