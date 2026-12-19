#pragma once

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

}  // namespace lama
