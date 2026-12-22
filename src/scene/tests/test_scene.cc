#include <doctest/doctest.h>

#include "scene/document.hh"
#include "scene/modifier_type.hh"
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

TEST_CASE("Names are unique, as in Blender")
{
  scene::register_shapes();
  scene::Scene s;
  const auto add = [&](const char *name) {
    return scene::add_object(s, name, scene::new_shape("sphere")).id;
  };
  const scene::ObjectId a = add("Sphere");
  const scene::ObjectId b = add("Sphere");
  const scene::ObjectId c = add("Sphere");
  CHECK(scene::find_object(s, a)->name == "Sphere");
  CHECK(scene::find_object(s, b)->name == "Sphere.001");
  CHECK(scene::find_object(s, c)->name == "Sphere.002");

  /* A duplicate of "Sphere.001" is "Sphere.003", not "Sphere.001.001". */
  const scene::ObjectId d = scene::duplicate_object(s, b);
  CHECK(scene::find_object(s, d)->name == "Sphere.003");

  /* Rename: kept as typed when free; spaces at the ends go; a taken name gets a number. */
  CHECK(scene::rename_object(s, a, "  Ball "));
  CHECK(scene::find_object(s, a)->name == "Ball");
  CHECK(scene::find_object_by_name(s, "Ball")->id == a);
  CHECK(scene::rename_object(s, c, "Ball"));
  CHECK(scene::find_object(s, c)->name == "Ball.001");
  /* Renaming to its own name keeps it (it does not count as taken by itself). */
  CHECK(scene::rename_object(s, c, "Ball.001"));
  CHECK(scene::find_object(s, c)->name == "Ball.001");
  /* "Sphere" is free again, so it is used as is. */
  CHECK(scene::rename_object(s, d, "Sphere"));
  CHECK(scene::find_object(s, d)->name == "Sphere");

  CHECK_FALSE(scene::rename_object(s, a, "   "));
  CHECK_FALSE(scene::rename_object(s, 999, "X"));
  CHECK(scene::find_object(s, a)->name == "Ball");
}

TEST_CASE("Collections: add, move, remove")
{
  scene::register_shapes();
  scene::Scene s;
  const scene::ObjectId ob = scene::add_object(s, "Box", scene::new_shape("box")).id;
  const scene::CollectionId a = scene::add_collection(s, scene::ROOT_COLLECTION);
  const scene::CollectionId b = scene::add_collection(s, a);
  CHECK(scene::find_collection(s, a)->name == "Collection");
  CHECK(scene::find_collection(s, b)->name == "Collection.001");
  CHECK(scene::parent_collection(s, b)->id == a);
  CHECK(scene::add_collection(s, 999) == base::NO_ID);

  /* Objects move between collections and are in exactly one. */
  CHECK(scene::object_collection(s, ob)->id == scene::ROOT_COLLECTION);
  CHECK(scene::move_object(s, ob, b));
  CHECK(scene::object_collection(s, ob)->id == b);
  CHECK(s.root.objects.empty());
  CHECK(scene::move_object(s, ob, scene::ROOT_COLLECTION));
  CHECK(scene::object_collection(s, ob)->id == scene::ROOT_COLLECTION);
  CHECK_FALSE(scene::move_object(s, ob, 999));

  /* A new object goes into the collection asked for; a duplicate next to its original. */
  const scene::ObjectId in_b = scene::add_object(s, "Sphere", scene::new_shape("sphere"), b).id;
  CHECK(scene::object_collection(s, in_b)->id == b);
  const scene::ObjectId copy = scene::duplicate_object(s, in_b);
  CHECK(scene::object_collection(s, copy)->id == b);

  /* A collection cannot go into itself or into its own child: that would be a loop. */
  CHECK_FALSE(scene::move_collection(s, a, a));
  CHECK_FALSE(scene::move_collection(s, a, b));
  CHECK_FALSE(scene::move_collection(s, scene::ROOT_COLLECTION, a));
  /* Moving b up to the root keeps what is inside it. */
  CHECK(scene::move_collection(s, b, scene::ROOT_COLLECTION));
  CHECK(scene::parent_collection(s, b)->id == scene::ROOT_COLLECTION);
  CHECK(scene::object_collection(s, in_b)->id == b);

  /* Collection names are unique too; the root cannot be renamed. */
  CHECK(scene::rename_collection(s, a, "Lights"));
  CHECK(scene::rename_collection(s, b, "Lights"));
  CHECK(scene::find_collection(s, b)->name == "Lights.001");
  CHECK_FALSE(scene::rename_collection(s, scene::ROOT_COLLECTION, "X"));

  /* Removing a collection moves its contents up; the active one falls back to the parent. */
  CHECK(scene::move_collection(s, b, a));
  s.active_collection = b;
  CHECK(scene::remove_collection(s, b));
  CHECK(scene::find_collection(s, b) == nullptr);
  CHECK(scene::object_collection(s, in_b)->id == a);
  CHECK(scene::object_collection(s, copy)->id == a);
  CHECK(s.active_collection == a);
  CHECK_FALSE(scene::remove_collection(s, scene::ROOT_COLLECTION));

  /* Removing an object takes it out of its collection. */
  CHECK(scene::remove_object(s, in_b));
  CHECK(scene::find_collection(s, a)->objects.size() == 1);
}

TEST_CASE("Every registered shape has defaults and a known formula")
{
  scene::register_shapes();
  for (const scene::ShapeType &type : scene::shape_types().all()) {
    CAPTURE(type.id);
    scene::Scene s;
    scene::add_object(s, type.label, scene::new_shape(type.id));
    const sdf::Program prog = scene::sdf_program(s);
    REQUIRE(prog.prims.size() == 1);
    /* Far away is far, so the formula exists (an unknown type gives 1e10). */
    const float d = sdf::distance(prog, {30, 30, 30});
    CHECK(d > 20.0f);
    CHECK(d < 60.0f);
  }
}

/* A sphere at the origin and a box at x = 1, each 1 m in radius / 2 m in size. */
struct TwoShapes {
  scene::Scene s;
  scene::ObjectId sphere, box;
  TwoShapes()
  {
    scene::register_shapes();
    scene::register_modifiers();
    sphere = scene::add_object(s, "Sphere", scene::new_shape("sphere")).id;
    scene::Object &b = scene::add_object(s, "Box", scene::new_shape("box"));
    b.transform.location = {1.0f, 0.0f, 0.0f};
    box = b.id;
  }
  /* Set a Boolean setting through its path, as the Properties editor does. */
  scene::ObjectId set(scene::ObjectId ob, size_t i, const char *prop, props::Value v)
  {
    return scene::set_property(s, scene::modifier_path(ob, i) + "/settings/" + prop, v);
  }
};

static int outputs(const sdf::Program &prog)
{
  int n = 0;
  for (const sdf::Instruction &in : prog.code) {
    n += in.op == sdf::OP_OUTPUT;
  }
  return n;
}

TEST_CASE("Boolean modifier: as in Blender, the other object stays drawn until hidden")
{
  TwoShapes t;
  REQUIRE(scene::add_modifier(t.s, t.sphere, "BOOLEAN"));
  /* No object chosen: nothing changes, both are drawn. */
  CHECK(scene::sdf_program(t.s).prims.size() == 2);

  CHECK(t.set(t.sphere, 0, "object", int(t.box)) == t.sphere);
  /* Both objects are drawn: the sphere (with a copy of the box) and the box itself. */
  CHECK(outputs(scene::sdf_program(t.s)) == 2);
  CHECK(sdf::distance(scene::sdf_program(t.s), {1.5f, 0, 0}) < 0.0f); /* the box itself */

  /* Hide the box with the eye: only the result is left, and the box is still used. */
  CHECK(scene::set_property(t.s, scene::object_path(t.box) + "/visible", false) == t.box);
  const sdf::Program prog = scene::sdf_program(t.s);
  CHECK(outputs(prog) == 1);
  /* Difference (the default): the box (x 0..2) cuts the sphere's right half away. */
  CHECK(sdf::distance(prog, {-0.5f, 0, 0}) < 0.0f);
  CHECK(sdf::distance(prog, {0.5f, 0, 0}) > 0.0f);
  CHECK(sdf::distance(prog, {1.5f, 0, 0}) > 0.0f);

  /* Union through the enum: the hidden box is copied into the sphere. */
  CHECK(t.set(t.sphere, 0, "operation", int(scene::BooleanModifier::UNION)) == t.sphere);
  CHECK(sdf::distance(scene::sdf_program(t.s), {1.5f, 0, 0}) < 0.0f);

  /* Switched off: as if it was not there. */
  scene::set_property(t.s, scene::modifier_path(t.sphere, 0) + "/show_viewport", false);
  CHECK(sdf::distance(scene::sdf_program(t.s), {1.5f, 0, 0}) > 0.0f);
}

TEST_CASE("Boolean modifier: a chain copies the whole result (C uses B, B uses A)")
{
  TwoShapes t; /* A = box at x 0..2, B = sphere at the origin */
  scene::Object &c = scene::add_object(t.s, "Cone", scene::new_shape("sphere"));
  c.transform.location = {0.0f, 5.0f, 0.0f};
  const scene::ObjectId cone = c.id;

  REQUIRE(scene::add_modifier(t.s, t.sphere, "BOOLEAN"));
  t.set(t.sphere, 0, "operation", int(scene::BooleanModifier::UNION));
  t.set(t.sphere, 0, "object", int(t.box));
  REQUIRE(scene::add_modifier(t.s, cone, "BOOLEAN"));
  t.set(cone, 0, "operation", int(scene::BooleanModifier::UNION));
  CHECK(t.set(cone, 0, "object", int(t.sphere)) == cone);

  /* Hide A and B: C alone shows all three. */
  scene::set_property(t.s, scene::object_path(t.box) + "/visible", false);
  scene::set_property(t.s, scene::object_path(t.sphere) + "/visible", false);
  const sdf::Program prog = scene::sdf_program(t.s);
  CHECK(outputs(prog) == 1);
  CHECK(sdf::distance(prog, {0, 5, 0}) < 0.0f);    /* C */
  CHECK(sdf::distance(prog, {-0.5f, 0, 0}) < 0.0f); /* B, through C */
  CHECK(sdf::distance(prog, {1.5f, 0, 0}) < 0.0f);  /* A, through B, through C */
  CHECK(sdf::evaluate(prog, {1.5f, 0, 0}).object_id == cone);
}

TEST_CASE("Boolean modifier: no loops, no dangling objects")
{
  TwoShapes t;
  REQUIRE(scene::add_modifier(t.s, t.sphere, "BOOLEAN"));
  REQUIRE(scene::add_modifier(t.s, t.box, "BOOLEAN"));
  CHECK(t.set(t.sphere, 0, "object", int(t.box)) == t.sphere);
  /* The box would use the sphere, which uses the box: refused. */
  CHECK(t.set(t.box, 0, "object", int(t.sphere)) == base::NO_ID);
  CHECK(std::get<scene::BooleanModifier>(scene::find_object(t.s, t.box)->modifiers[0].data).object == 0);
  CHECK(scene::uses_object(t.s, t.sphere, t.box));
  CHECK_FALSE(scene::uses_object(t.s, t.box, t.sphere));

  /* Deleting the box: the sphere's Boolean now uses nothing. */
  scene::remove_object(t.s, t.box);
  CHECK(std::get<scene::BooleanModifier>(scene::find_object(t.s, t.sphere)->modifiers[0].data).object == 0);
  CHECK(scene::sdf_program(t.s).prims.size() == 1);
}

TEST_CASE("Boolean modifier with a collection")
{
  TwoShapes t;
  const scene::CollectionId cutters = scene::add_collection(t.s, scene::ROOT_COLLECTION, "Cutters");
  scene::move_object(t.s, t.box, cutters);
  scene::Object &b2 = scene::add_object(t.s, "Box", scene::new_shape("box"), cutters);
  b2.transform.location = {-1.2f, 0.0f, 0.0f};
  const scene::ObjectId box2 = b2.id;
  scene::find_object(t.s, t.box)->transform.location = {1.2f, 0.0f, 0.0f};

  REQUIRE(scene::add_modifier(t.s, t.sphere, "BOOLEAN"));
  t.set(t.sphere, 0, "operand_type", int(scene::BooleanModifier::COLLECTION));
  t.set(t.sphere, 0, "collection", int(cutters));
  CHECK(scene::boolean_operands(t.s, t.sphere, std::get<scene::BooleanModifier>(
                                                   scene::find_object(t.s, t.sphere)->modifiers[0].data))
            .size() == 2);
  CHECK(outputs(scene::sdf_program(t.s)) == 3); /* the boxes stay drawn too, as in Blender */

  /* Hide the boxes. Both still cut (x 0.2..2.2 and -2.2..-0.2): a slice around x = 0 is left. */
  scene::find_object(t.s, t.box)->visible = false;
  scene::find_object(t.s, box2)->visible = false;
  const sdf::Program prog = scene::sdf_program(t.s);
  CHECK(sdf::distance(prog, {0, 0, 0.5f}) < 0.0f);
  CHECK(sdf::distance(prog, {0.5f, 0, 0}) > 0.0f);
  CHECK(sdf::distance(prog, {-0.5f, 0, 0}) > 0.0f);
}

TEST_CASE("Modifier stack: names, order, copy")
{
  TwoShapes t;
  scene::add_modifier(t.s, t.sphere, "ROUND");
  scene::add_modifier(t.s, t.sphere, "ROUND");
  scene::add_modifier(t.s, t.sphere, "SOLIDIFY");
  const auto &mods = scene::find_object(t.s, t.sphere)->modifiers;
  CHECK(mods[0].name == "Round");
  CHECK(mods[1].name == "Round.001");

  /* Renaming by path keeps names unique. */
  CHECK(scene::set_property(t.s, scene::modifier_path(t.sphere, 2) + "/name", std::string("Round")) ==
        t.sphere);
  CHECK(mods[2].name == "Round.002");

  CHECK(scene::move_modifier(t.s, t.sphere, "Round.002", 0));
  CHECK(mods[0].name == "Round.002");
  CHECK(scene::duplicate_modifier(t.s, t.sphere, "Round.002"));
  CHECK(mods[1].name == "Round.003");
  CHECK(std::holds_alternative<scene::SolidifyModifier>(mods[1].data));
  CHECK(scene::remove_modifier(t.s, t.sphere, "Round"));
  CHECK(mods.size() == 3);

  /* Lights cannot have modifiers. */
  scene::ObjectId light = scene::add_object(t.s, "Light", scene::Light{}).id;
  CHECK(scene::add_modifier(t.s, light, "ROUND") == nullptr);

  /* Round grows the sphere: with only a Round of 0.5, x = 1.4 is inside. */
  scene::Scene s;
  const scene::ObjectId ball = scene::add_object(s, "Ball", scene::new_shape("sphere")).id;
  scene::add_modifier(s, ball, "ROUND");
  scene::set_property(s, scene::modifier_path(ball, 0) + "/settings/radius", 0.5f);
  CHECK(sdf::distance(scene::sdf_program(s), {1.4f, 0, 0}) < 0.0f);
}
