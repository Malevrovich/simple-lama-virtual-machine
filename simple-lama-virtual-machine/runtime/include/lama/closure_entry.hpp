#pragma once

#include <cstddef>
#include <cstdint>

#include "lama/lama_value.hpp"

namespace lama {

// Field zero keeps the original signed reference in the low 32 bits of a Lama integer.
struct ClosureEntry {
  std::size_t module_index;
  std::int32_t reference;

  constexpr LamaValue Pack() const noexcept;
  static constexpr ClosureEntry Unpack(LamaValue value);
};

constexpr LamaValue ClosureEntry::Pack() const noexcept {
  const auto bits = (static_cast<std::uint64_t>(module_index) << 32) | static_cast<std::uint32_t>(reference);
  return BoxInteger(static_cast<std::int64_t>(bits));
}

constexpr ClosureEntry ClosureEntry::Unpack(LamaValue value) {
  const auto bits = static_cast<std::uint64_t>(UnboxInteger(value));
  return {static_cast<std::size_t>(bits >> 32), static_cast<std::int32_t>(bits)};
}

}  // namespace lama
