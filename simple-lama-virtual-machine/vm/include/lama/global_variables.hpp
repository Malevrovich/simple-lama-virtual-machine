#pragma once

#include <algorithm>
#include <cstddef>
#include <span>

#include "lama/error.hpp"
#include "lama/lama_value.hpp"

namespace lama {

class GlobalVariables {
 public:
  explicit GlobalVariables(std::span<LamaValue> slots) noexcept;

  LamaValue& At(std::size_t index);

 private:
  std::span<LamaValue> slots_;
};

inline GlobalVariables::GlobalVariables(std::span<LamaValue> slots) noexcept : slots_(slots) {
  std::ranges::fill(slots_, BoxInteger(0));
}

inline LamaValue& GlobalVariables::At(std::size_t index) {
  if (index >= slots_.size()) {
    throw Error("global index {} out of range ({} globals)", index, slots_.size());
  }
  return slots_[index];
}

}  // namespace lama
