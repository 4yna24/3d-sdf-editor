#include "wm/undo.hh"

namespace wm {

void UndoStack::reset(const scene::Scene &scene)
{
  steps_.clear();
  steps_.push_back({"Original", scene});
  current_ = 0;
}

void UndoStack::push(const scene::Scene &scene, const std::string &label, bool merge)
{
  if (merge && current_ > 0 && current_ + 1 == steps_.size()) {
    steps_[current_].scene = scene;
    return;
  }
  steps_.resize(current_ + 1); /* Drop what was undone: it cannot be redone any more. */
  steps_.push_back({label, scene});
  if (steps_.size() > MAX_STEPS) {
    steps_.erase(steps_.begin());
  }
  current_ = steps_.size() - 1;
}

bool UndoStack::can_undo() const
{
  return current_ > 0;
}

bool UndoStack::can_redo() const
{
  return current_ + 1 < steps_.size();
}

bool UndoStack::undo(scene::Scene &scene)
{
  if (!can_undo()) {
    return false;
  }
  scene = steps_[--current_].scene;
  return true;
}

bool UndoStack::redo(scene::Scene &scene)
{
  if (!can_redo()) {
    return false;
  }
  scene = steps_[++current_].scene;
  return true;
}

}  // namespace wm
