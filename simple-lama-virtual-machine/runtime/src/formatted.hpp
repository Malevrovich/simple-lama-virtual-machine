#pragma once

#include <span>

#include "lama/lama_value.hpp"

namespace lama {

LamaValue Printf(std::span<LamaValue> arguments);
LamaValue Sprintf(std::span<LamaValue> arguments);
LamaValue Failure(std::span<LamaValue> arguments);

}  // namespace lama
