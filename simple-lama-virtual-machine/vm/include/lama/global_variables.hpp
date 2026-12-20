#pragma once

#include <algorithm>
#include <cstddef>
#include <span>

#include "lama/error.hpp"
#include "lama/lama_value.hpp"
#include "lama/module_table.hpp"

namespace lama {

class GlobalVariables {
 public:
  explicit GlobalVariables(std::span<LamaValue> slots) noexcept;

  LamaValue& At(const LoadedModule& module, std::size_t index);

 private:
  std::span<LamaValue> slots_;
};

inline GlobalVariables::GlobalVariables(std::span<LamaValue> slots) noexcept : slots_(slots) {
  std::ranges::fill(slots_, BoxInteger(0));
}

inline LamaValue& GlobalVariables::At(const LoadedModule& module, std::size_t index) {
  const auto count = module.bytecode.GlobalCount();
  if (index >= count) {
    throw Error("global index {} out of range ({} globals)", index, count);
  }
  return slots_[module.globals_base + index];
}

}  // namespace lama
