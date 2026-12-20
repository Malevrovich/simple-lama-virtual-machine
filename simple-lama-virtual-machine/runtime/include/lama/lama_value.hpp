#pragma once

#include <cstdint>
#include <type_traits>

#include <runtime_common.h>

#include "lama/error.hpp"

namespace lama {

using LamaValue = std::int64_t;
static_assert(std::is_same_v<LamaValue, aint>);
static_assert(sizeof(LamaValue) == sizeof(void*));

// Both heap references and external pointers are untagged.
constexpr bool IsInteger(LamaValue value) noexcept { return UNBOXED(value) != 0; }

constexpr LamaValue BoxInteger(std::int64_t value) noexcept { return BOX(value); }

constexpr std::int64_t UnboxInteger(LamaValue value) {
  if (!IsInteger(value)) {
    throw Error("expected an integer");
  }
  return UNBOX(value);
}

}  // namespace lama
