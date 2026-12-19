#pragma once

#include "lama/bytecode_reader.hpp"
#include "lama/instructions/op.hpp"
#include "lama/vm.hpp"

namespace lama {

using Begin = Op<Opcode::BEGIN, Operands<Uint32, Uint32>>;

template <>
inline void Begin::Execute(VM& vm) {
  const auto [arguments, locals] = vm.ReadOperands<Begin>();
  vm.Begin(arguments, locals);
}

using End = Op<Opcode::END, Operands<>>;

template <>
inline void End::Execute(VM& vm) {
  vm.Return();
}

using Call = Op<Opcode::CALL, Operands<Reference, Uint32>>;

template <>
void Call::Execute(VM& vm);

using Line = Op<Opcode::LINE, Operands<Uint32>>;

template <>
inline void Line::Execute(VM& vm) {
  vm.ReadOperands<Line>();
}

}  // namespace lama
