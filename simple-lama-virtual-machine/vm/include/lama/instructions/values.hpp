#pragma once

#include <utility>

#include "lama/instruction_set.hpp"
#include "lama/lama_value.hpp"
#include "lama/vm.hpp"

namespace lama {

inline void Execute(Const op, VM& vm) {
  const auto [value] = op.ReadOperands(vm.Reader());
  vm.Push(BoxInteger(value));
}

inline void Execute(Drop, VM& vm) { vm.Pop(); }

inline void Execute(Dup, VM& vm) { vm.Push(vm.RequireOperands(1).front()); }

inline void Execute(Swap, VM& vm) {
  const auto values = vm.RequireOperands(2);
  std::swap(values[0], values[1]);
}

}  // namespace lama
