/* Fly mode: move the viewport camera like in a game.
 *
 *   Mouse          look around (the cursor is hidden and captured)
 *   W A S D        forward, left, back, right
 *   Q / E          down / up
 *   Wheel          slower / faster
 *   Esc, Enter, any click   stop; the camera stays where it is
 *
 * A modal operator, like dragging an area edge: exec() starts it, then wm sends every event to
 * modal() until it returns Finished. modal_timer = true makes wm send a Timer event every frame,
 * so the camera keeps moving while a key is held down. */

#include <cmath>

#include "editors/space_view3d/view3d_intern.hh"
#include "platform/platform.hh"
#include "wm/keymap.hh"
#include "wm/operator.hh"
#include "wm/window_manager.hh"

namespace editors::view3d {

using namespace wm;

static constexpr float LOOK_SPEED = 0.003f;   /* Radians per pixel of mouse movement. */
static constexpr float START_SPEED = 4.0f;    /* Meters per second. */
static constexpr float WHEEL_FACTOR = 1.25f;  /* One wheel step changes the speed this much. */

/* The keys that move, and the name they are remembered under in the operator's args. */
static const char *move_key_name(Key key)
{
  switch (key) {
    case Key::W: return "w";
    case Key::A: return "a";
    case Key::S: return "s";
    case Key::D: return "d";
    case Key::Q: return "q";
    case Key::E: return "e";
    default: return nullptr;
  }
}

static float held(const props::Values &args, const char *key)
{
  return args.get<bool>(key) ? 1.0f : 0.0f;
}

static Result stop(Context &ctx)
{
  if (ctx.window) {
    platform::set_mouse_captured(ctx.window->native, false);
  }
  return Result::Finished; /* The camera stays where it is. */
}

static Result fly_modal(Context &ctx, props::Values &args, const Event &e)
{
  ViewportCamera *camera = viewport_camera(ctx.area);
  if (!camera) {
    return stop(ctx);
  }
  switch (e.type) {
    case EventType::MouseMove:
      /* Mouse right → turn right (yaw goes down); mouse down → look down. */
      camera->turn(-e.mouse_delta.x * LOOK_SPEED, -e.mouse_delta.y * LOOK_SPEED);
      return Result::Running;

    case EventType::MouseWheel: {
      const float speed = args.get<float>("speed", START_SPEED) * std::pow(WHEEL_FACTOR, e.wheel.y);
      args.set("speed", glm::clamp(speed, 0.1f, 500.0f));
      return Result::Running;
    }

    case EventType::KeyDown:
      if (e.key == Key::Escape || e.key == Key::Enter) {
        return stop(ctx);
      }
      if (const char *name = move_key_name(e.key)) {
        args.set(name, true);
      }
      return Result::Running;

    case EventType::KeyUp:
      if (const char *name = move_key_name(e.key)) {
        args.set(name, false);
      }
      return Result::Running;

    case EventType::MouseDown:
      return stop(ctx);

    case EventType::Timer: {
      /* Move by speed × time, so it is just as fast at 30 or 144 frames per second. */
      const base::vec3 move = camera->forward() * (held(args, "w") - held(args, "s")) +
                              camera->right() * (held(args, "d") - held(args, "a")) +
                              base::vec3(0.0f, 0.0f, 1.0f) * (held(args, "e") - held(args, "q"));
      if (glm::length(move) > 0.0f) {
        camera->position += glm::normalize(move) * args.get<float>("speed", START_SPEED) * e.dt;
      }
      return Result::Running;
    }

    default:
      return Result::Running;
  }
}

void register_fly_operator()
{
  OperatorType ot;
  ot.id = "view3d.fly";
  ot.label = "Fly Navigation";
  ot.description = "Move the view with WASD and the mouse. Esc or click to stop";
  ot.poll = [](const Context &ctx) {
    return ctx.window && viewport_camera(ctx.area) != nullptr;
  };
  ot.exec = [](Context &ctx, props::Values &args) {
    platform::set_mouse_captured(ctx.window->native, true);
    args.set("speed", START_SPEED);
    return Result::Running; /* Running + modal → wm sends it every event from now on. */
  };
  ot.modal = fly_modal;
  ot.modal_timer = true;
  register_operator(std::move(ot));

  /* A hotkey later is one line, and the View menu shows it automatically:
   *   wm::keymap("View3D").add_key(Key::..., {...}, "view3d.fly");  */
}

}  // namespace editors::view3d
