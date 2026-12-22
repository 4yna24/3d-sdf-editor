#pragma once

/* The property descriptions of scene data, and paths to reach them.
 * Blender's equivalent is RNA (rna_object.cc, ...). See ai/scene.md, "Property descriptions".
 *
 * A path names one struct:          "objects/2", "objects/2/transform", "objects/2/modifiers/0/settings"
 * plus a property id names a value: "objects/2/visible", "objects/2/transform/location"
 *
 * Read through resolve() + desc.get. Write only through set_property(): it clamps the value
 * and bumps the version numbers, so the viewport knows what to update. */

#include <string>
#include <string_view>

#include "props/props.hh"
#include "scene/scene.hh"

namespace scene {

/** location, rotation (Unit::Angle, stored in radians), scale. */
const props::StructDesc &transform_desc();
/** The object's own values, at "objects/<id>": visible (the Outliner's eye). */
const props::StructDesc &object_desc();

/** "objects/2" */
std::string object_path(ObjectId id);

/** "objects/2/modifiers/0". Add "/settings" for the modifier's own settings (blend, ...). */
std::string modifier_path(ObjectId id, size_t index);

/** The struct at `path`. Empty Ref when the path is wrong or the object is gone. */
props::Ref resolve(Scene &scene, std::string_view path);

/** Set the value at `path` ("objects/2/transform/location").
 * Returns the object that changed, or NO_ID when nothing was set. */
ObjectId set_property(Scene &scene, std::string_view path, const props::Value &value);

}  // namespace scene
