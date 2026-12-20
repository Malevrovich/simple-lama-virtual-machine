#pragma once

#include <algorithm>
#include <cstddef>
#include <span>

#include "lama/error.hpp"
#include "lama/lama_value.hpp"

namespace lama {

class OperandStack {
 public:
  explicit OperandStack(std::span<LamaValue> slots) noexcept : slots_(slots) {}
  OperandStack(const OperandStack&) = delete;
  OperandStack& operator=(const OperandStack&) = delete;

  std::size_t Depth() const noexcept { return top_ - base_; }
  std::size_t Size() const noexcept { return top_; }
  std::span<LamaValue> RequireOperands(std::size_t count);
  void Push(LamaValue value);
  LamaValue Pop();

  template <typename Operation>
  void Apply(std::size_t count, Operation operation);

  std::span<LamaValue> Values() noexcept { return slots_.first(top_); }

  std::size_t TakeInputs(std::size_t count);
  void AddSlots(std::size_t count);
  void Restore(std::size_t result_slot, std::size_t caller_base);

 private:
  void RequireSpace(std::size_t count) const;

  std::span<LamaValue> slots_;
  std::size_t base_ = 0;
  std::size_t top_ = 0;
};

inline std::span<LamaValue> OperandStack::RequireOperands(std::size_t count) {
  if (count > Depth()) {
    throw Error("operand stack underflow (needed {}, available {})", count, Depth());
  }
  return Values().last(count);
}

inline void OperandStack::RequireSpace(std::size_t count) const {
  const auto available = slots_.size() - top_;
  if (count > available) {
    throw Error("value stack overflow (needed {}, available {})", count, available);
  }
}

inline void OperandStack::Push(LamaValue value) {
  RequireSpace(1);
  slots_[top_++] = value;
}

inline LamaValue OperandStack::Pop() {
  const auto value = RequireOperands(1).front();
  --top_;
  return value;
}

template <typename Operation>
void OperandStack::Apply(std::size_t count, Operation operation) {
  const auto inputs = RequireOperands(count);
  if (count == 0) {
    RequireSpace(1);
  }

  // Keep the inputs live until the operation returns, even if it triggers GC.
  const auto result = operation(inputs);
  const auto result_slot = top_ - count;
  slots_[result_slot] = result;
  top_ = result_slot + 1;
}

inline std::size_t OperandStack::TakeInputs(std::size_t count) {
  RequireOperands(count);
  base_ = top_;
  return top_ - count;
}

inline void OperandStack::AddSlots(std::size_t count) {
  RequireSpace(count);
  std::ranges::fill(slots_.subspan(top_, count), BoxInteger(0));
  top_ += count;
  base_ = top_;
}

inline void OperandStack::Restore(std::size_t result_slot, std::size_t caller_base) {
  if (Depth() != 1) {
    throw Error("END expects exactly one result, got {}", Depth());
  }
  if (caller_base > result_slot || result_slot > base_) {
    throw Error("invalid operand stack boundaries on return");
  }
  slots_[result_slot] = slots_[base_];
  top_ = result_slot + 1;
  base_ = caller_base;
}

}  // namespace lama
