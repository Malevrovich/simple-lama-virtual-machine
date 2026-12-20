#pragma once

#include <array>
#include <cstddef>
#include <span>

#include "lama/error.hpp"
#include "lama/lama_value.hpp"

namespace lama {

class ValueStorage {
 public:
  // 1,048,576 values (8 MiB) shared by globals and the operand stack.
  static constexpr std::size_t kCapacity = 1 << 20;

  explicit ValueStorage(std::size_t global_count);
  ValueStorage(const ValueStorage&) = delete;
  ValueStorage& operator=(const ValueStorage&) = delete;

  std::span<LamaValue> GlobalSlots() noexcept { return Slots().first(global_count_); }
  std::span<LamaValue> StackSlots() noexcept { return Slots().subspan(global_count_); }

  // stack_size is the occupied prefix of StackSlots(), including suspended callers.
  std::span<LamaValue> LiveRoots(std::size_t stack_size) noexcept { return Slots().first(global_count_ + stack_size); }

 private:
  std::span<LamaValue> Slots() noexcept { return std::span(words_).subspan<1>(); }

  // The GC starts scanning one word past __gc_stack_top.
  std::array<LamaValue, kCapacity + 1> words_;
  std::size_t global_count_;
};

inline ValueStorage::ValueStorage(std::size_t global_count) : global_count_(global_count) {
  if (global_count > kCapacity) {
    throw Error("program declares {} globals, value storage holds {} slots", global_count, kCapacity);
  }
}

}  // namespace lama
