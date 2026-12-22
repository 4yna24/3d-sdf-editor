#pragma once

/* Every change and every action from a menu or hotkey is an operator.
 * See ai/code-structure.md, "Operators". */

#include <functional>
#include <string>

#include "platform/event.hh"
#include "props/props.hh"
#include "wm/context.hh"

namespace wm {

using platform::Event;

enum class Result { Finished, Cancelled, Running, PassThrough };

struct OperatorType {
  std::string id;          /* "object.delete" */
  std::string label;       /* "Delete": menus, undo history, search. */
  std::string description; /* Tooltip. */
  props::StructDesc args;  /* Its inputs. */
  bool undo = false;       /* Push one undo step when it finishes. */
  /** After it finishes, show its args in the "Adjust Last Operation" panel (bottom left of the
   * area it ran in, as Blender's). Changing a value there undoes the step and runs exec() again
   * with the new args: still one undo step. Needs undo = true and an exec that only reads args.
   * Args with a `visible` that returns false are not shown (Blender's hidden properties). */
  bool redo = false;
  /** While modal: get an EventType::Timer event every frame, with Event::dt. For things that
   * move while a key is held (fly mode); without it the main loop sleeps between events. */
  bool modal_timer = false;

  std::function<bool(const Context &)> poll;                                /* Can it run? */
  std::function<Result(Context &, props::Values &)> exec;                   /* The work. */
  std::function<Result(Context &, props::Values &, const Event &)> invoke;  /* From mouse/key. */
  std::function<Result(Context &, props::Values &, const Event &)> modal;   /* While Running. */
};

void register_operator(OperatorType type);
const OperatorType *find_operator(const std::string &id);

}  // namespace wm
