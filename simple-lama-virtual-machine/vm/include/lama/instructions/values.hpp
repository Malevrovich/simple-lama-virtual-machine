#pragma once

#include <utility>

#include "lama/bytecode_reader.hpp"
#include "lama/instructions/op.hpp"
#include "lama/lama_value.hpp"
#include "lama/vm.hpp"

namespace lama {

using Const = Op<Opcode::CONST, Operands<Int32>>;

template <>
inline void Const::Execute(VM& vm) {
  const auto [value] = vm.ReadOperands<Const>();
  vm.Push(BoxInteger(value));
}

using Drop = Op<Opcode::DROP, Operands<>>;

template <>
inline void Drop::Execute(VM& vm) {
  vm.Pop();
}

using Dup = Op<Opcode::DUP, Operands<>>;

template <>
inline void Dup::Execute(VM& vm) {
  vm.Push(vm.RequireOperands(1).front());
}

using Swap = Op<Opcode::SWAP, Operands<>>;

template <>
inline void Swap::Execute(VM& vm) {
  const auto values = vm.RequireOperands(2);
  std::swap(values[0], values[1]);
}

}  // namespace lama
