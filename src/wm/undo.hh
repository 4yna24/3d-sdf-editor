#pragma once

/* Undo stores copies of the scene, one per finished operator with undo = true.
 * Scenes are small, so a whole copy is simple and safe. See ai/code-structure.md, "Undo".
 *
 *   steps:   [file opened] [Add Sphere] [Move] [Select]
 *                                               ^ current: the state the scene is in now
 *   undo  = current goes one left, the scene becomes that copy.
 *   push  = steps right of current are dropped (they were undone), the new copy is added. */

#include <string>
#include <vector>

#include "scene/scene.hh"

namespace wm {

class UndoStack {
 public:
  /** Forget every step. `scene` is the first state (a new or opened file). */
  void reset(const scene::Scene &scene);
  /** A copy of the scene after an operator. `merge` = put it in the last step instead of adding
   * one (a number dragged over many frames is one step). */
  void push(const scene::Scene &scene, const std::string &label, bool merge = false);
  bool can_undo() const;
  bool can_redo() const;
  bool undo(scene::Scene &scene);
  bool redo(scene::Scene &scene);

 private:
  struct Step {
    std::string label;
    scene::Scene scene;
  };
  static constexpr size_t MAX_STEPS = 64; /* The oldest go first. */
  std::vector<Step> steps_;
  size_t current_ = 0;
};

}  // namespace wm
