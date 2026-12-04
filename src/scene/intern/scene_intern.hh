#pragma once

/* Shared inside scene/intern. */

#include <functional>
#include <string>
#include <string_view>

namespace scene {

/** `name` with the spaces at both ends removed. */
std::string trimmed(std::string_view name);
/** The first of "name", "base.001", "base.002", ... that is not `taken`. */
std::string unique_name(std::string_view name,
                        const std::function<bool(const std::string &)> &taken);

}  // namespace scene
