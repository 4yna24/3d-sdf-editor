#include <doctest/doctest.h>

#include "wm/undo.hh"

/* The world's ambient value stands for "the scene changed". */
static scene::Scene with(float ambient)
{
  scene::Scene s;
  s.world.ambient = ambient;
  return s;
}

TEST_CASE("Undo: steps, redo, a new step drops what was undone")
{
  wm::UndoStack undo;
  scene::Scene s = with(0.0f);
  undo.reset(s);
  CHECK_FALSE(undo.can_undo());

  undo.push(s = with(1.0f), "Move");
  undo.push(s = with(2.0f), "Select");
  CHECK(undo.undo(s));
  CHECK(s.world.ambient == 1.0f);
  CHECK(undo.undo(s));
  CHECK(s.world.ambient == 0.0f);
  CHECK_FALSE(undo.undo(s));
  CHECK(undo.redo(s));
  CHECK(s.world.ambient == 1.0f);

  undo.push(s = with(5.0f), "Rotate"); /* "Select" can no longer be redone. */
  CHECK_FALSE(undo.can_redo());
  CHECK(undo.undo(s));
  CHECK(s.world.ambient == 1.0f);
}

TEST_CASE("Undo: a merged push changes the last step (one drag = one step)")
{
  wm::UndoStack undo;
  scene::Scene s = with(0.0f);
  undo.reset(s);
  undo.push(s = with(1.0f), "Set Value");
  undo.push(s = with(2.0f), "Set Value", true);
  undo.push(s = with(3.0f), "Set Value", true);
  CHECK(undo.undo(s));
  CHECK(s.world.ambient == 0.0f);
  CHECK_FALSE(undo.can_undo());
}
