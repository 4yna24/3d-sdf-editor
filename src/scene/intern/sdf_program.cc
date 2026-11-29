#include "scene/sdf_program.hh"

#include "scene/shape_type.hh"

namespace scene {


sdf::Program sdf_program(const Scene &scene)
{
  sdf::Program program;
  for (const auto &[id, ob] : scene.objects) {
    const SdfShape *shape = std::get_if<SdfShape>(&ob.data);
    if (!ob.visible || !shape) {
      continue;
    }
    const ShapeType *type = shape_types().find(shape->type);
    if (!type) {
      continue;
    }
    sdf::Primitive &prim = program.prims.emplace_back();
    prim.type = type->prim;
    prim.combine = shape->combine;
    prim.object_id = id;
    std::copy(shape->params.begin(), shape->params.end(), prim.params);
    prim.inverse_transform = glm::inverse(matrix(ob.transform));
    /* The formula runs in object space, where scale is gone. Scaling by 2 makes the real
     * distance 2x the object-space one. With uneven scale there is no single factor; the
     * smallest one gives a distance that is never too big, so ray marching never steps
     * through a surface (it only takes a few more steps). */
    const base::vec3 s = glm::abs(ob.transform.scale);
    prim.distance_scale = glm::min(s.x, glm::min(s.y, s.z));
    prim.color = base::vec4(shape->material.color, 1.0f);
  }
  return program;
}

}  // namespace scene
