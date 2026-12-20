#pragma once

#include <algorithm>
#include <cstddef>
#include <cstring>
#include <span>

#include "lama/error.hpp"
#include "lama/lama_value.hpp"
#include "lama/module_table.hpp"

namespace lama {

// Module slots are LamaValue objects, but the C runtime declares its slot as void*.
class GlobalSlot {
 public:
  explicit GlobalSlot(LamaValue& slot) noexcept : address_(&slot) {}
  explicit GlobalSlot(void*& slot) noexcept : address_(&slot) {}

  LamaValue Load() const noexcept;
  void Store(LamaValue value) const noexcept { std::memcpy(address_, &value, sizeof(value)); }

 private:
  void* address_;
};

inline LamaValue GlobalSlot::Load() const noexcept {
  LamaValue value;
  std::memcpy(&value, address_, sizeof(value));
  return value;
}

class GlobalVariables {
 public:
  explicit GlobalVariables(std::span<LamaValue> slots) noexcept;

  GlobalSlot At(const LoadedModule& module, std::size_t index);

 private:
  std::span<LamaValue> slots_;
};

inline GlobalVariables::GlobalVariables(std::span<LamaValue> slots) noexcept : slots_(slots) {
  std::ranges::fill(slots_, BoxInteger(0));
}

inline GlobalSlot GlobalVariables::At(const LoadedModule& module, std::size_t index) {
  const auto count = module.bytecode.GlobalCount();
  if (index >= count) {
    throw Error("global index {} out of range ({} globals)", index, count);
  }
  return GlobalSlot{slots_[module.globals_base + index]};
}

}  // namespace lama
