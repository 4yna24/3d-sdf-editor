#include "scene/sdf_program.hh"

#include <algorithm>

#include "base/log.hh"
#include "scene/modifier_type.hh"
#include "scene/shape_type.hh"

namespace scene {

/* Turns objects and their modifier stacks into steps for the stack calculator (sdf::OpCode).
 *
 *   Sphere with [Boolean Difference Box, blend 0.2], [Round 0.1]:
 *     PRIM sphere      stack: sphere
 *     PRIM box         stack: sphere, box          (the box with its own modifiers)
 *     SUBTRACT 0.2     stack: sphere − box
 *     ROUND 0.1        stack: round(sphere − box)
 *     OUTPUT           finished: one object
 *
 * A collection operand: PRIM a, PRIM b, UNION, PRIM c, UNION, ... then the Boolean's step. */
class Compiler {
 public:
  Compiler(const Scene &scene, sdf::Program &program) : scene_(scene), program_(program) {}

  /** One drawn object, with everything it uses. Nothing is added when it does not fit. */
  void add_root(const Object &ob)
  {
    const size_t prims_before = program_.prims.size();
    const size_t code_before = program_.code.size();
    depth_ = max_depth_ = 0;
    if (!emit_object(ob.id)) {
      return;
    }
    if (max_depth_ > sdf::MAX_STACK) {
      base::log_warning("'{}' has Boolean modifiers nested too deep ({} > {}); it is not drawn",
                        ob.name,
                        max_depth_,
                        sdf::MAX_STACK);
      program_.prims.resize(prims_before);
      program_.code.resize(code_before);
      return;
    }
    emit(sdf::OP_OUTPUT, int(ob.id), 0.0f);
  }

 private:
  const Scene &scene_;
  sdf::Program &program_;
  std::vector<ObjectId> path_; /* Objects being emitted, to stop loops (a uses b uses a). */
  int depth_ = 0, max_depth_ = 0;

  void emit(sdf::OpCode op, int index, float value)
  {
    program_.code.push_back({op, index, value});
    if (op == sdf::OP_PRIM) {
      max_depth_ = std::max(max_depth_, ++depth_);
    }
    else if (op == sdf::OP_UNION || op == sdf::OP_SUBTRACT || op == sdf::OP_INTERSECT ||
             op == sdf::OP_OUTPUT) {
      depth_--;
    }
  }

  /* Pushes exactly one entry and returns true, or pushes nothing and returns false. */
  bool emit_object(ObjectId id)
  {
    const Object *ob = find_object(scene_, id);
    const SdfShape *shape = ob ? std::get_if<SdfShape>(&ob->data) : nullptr;
    const ShapeType *type = shape ? shape_types().find(shape->type) : nullptr;
    if (!type || std::ranges::find(path_, id) != path_.end()) {
      return false;
    }
    path_.push_back(id);

    emit(sdf::OP_PRIM, int(program_.prims.size()), 0.0f);
    program_.prims.push_back(primitive(*ob, *shape, *type));

    for (const Modifier &m : ob->modifiers) {
      if (!m.show_viewport) {
        continue;
      }
      if (const auto *b = std::get_if<BooleanModifier>(&m.data)) {
        emit_boolean(*ob, *b);
      }
      else if (const auto *s = std::get_if<SolidifyModifier>(&m.data)) {
        emit(sdf::OP_SHELL, 0, s->thickness * 0.5f);
      }
      else if (const auto *r = std::get_if<RoundModifier>(&m.data)) {
        emit(sdf::OP_ROUND, 0, r->radius);
      }
    }

    path_.pop_back();
    return true;
  }

  void emit_boolean(const Object &owner, const BooleanModifier &b)
  {
    /* All operands first, joined (sharp) into one, as Blender joins a collection operand. */
    int count = 0;
    for (const ObjectId operand : boolean_operands(scene_, owner.id, b)) {
      if (emit_object(operand)) {
        if (count > 0) {
          emit(sdf::OP_UNION, 0, 0.0f);
        }
        count++;
      }
    }
    if (count == 0) {
      return; /* No object chosen yet: the modifier does nothing, as in Blender. */
    }
    const sdf::OpCode op = b.operation == BooleanModifier::UNION       ? sdf::OP_UNION
                           : b.operation == BooleanModifier::INTERSECT ? sdf::OP_INTERSECT
                                                                       : sdf::OP_SUBTRACT;
    emit(op, 0, b.blend);
  }

  static sdf::Primitive primitive(const Object &ob, const SdfShape &shape, const ShapeType &type)
  {
    sdf::Primitive prim;
    prim.type = type.prim;
    prim.object_id = ob.id;
    std::copy(shape.params.begin(), shape.params.end(), prim.params);
    prim.inverse_transform = glm::inverse(matrix(ob.transform));
    /* The formula runs in object space, where scale is gone. Scaling by 2 makes the real
     * distance 2x the object-space one. With uneven scale there is no single factor; the
     * smallest one gives a distance that is never too big, so ray marching never steps
     * through a surface (it only takes a few more steps). */
    const base::vec3 s = glm::abs(ob.transform.scale);
    prim.distance_scale = glm::min(s.x, glm::min(s.y, s.z));
    prim.color = base::vec4(shape.material.color, 1.0f);
    return prim;
  }
};

sdf::Program sdf_program(const Scene &scene)
{
  sdf::Program program;
  Compiler compiler(scene, program);
  /* Objects used by a Boolean are drawn only through it. */
  const std::set<ObjectId> operands = operand_objects(scene);
  for (const auto &[id, ob] : scene.objects) {
    if (ob.visible && !operands.contains(id)) {
      compiler.add_root(ob);
    }
  }
  return program;
}

}  // namespace scene
