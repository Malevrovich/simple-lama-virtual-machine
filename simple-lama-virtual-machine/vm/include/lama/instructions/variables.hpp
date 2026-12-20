#pragma once

#include "lama/bytecode_reader.hpp"
#include "lama/instructions/op.hpp"
#include "lama/vm.hpp"

namespace lama {

using LoadGlobal = Op<Opcode::LD_GLO, Operands<Reference>>;

template <>
inline void LoadGlobal::Execute(VM& vm) {
  const auto [source] = vm.ReadOperands<LoadGlobal>();
  vm.Push(vm.ResolveGlobal(source, LoadGlobal::Mnemonic).Load());
}

using LoadLocal = Op<Opcode::LD_LOC, Operands<Uint32>>;

template <>
inline void LoadLocal::Execute(VM& vm) {
  const auto [index] = vm.ReadOperands<LoadLocal>();
  vm.Push(vm.Local(index));
}

using LoadArgument = Op<Opcode::LD_ARG, Operands<Uint32>>;

template <>
inline void LoadArgument::Execute(VM& vm) {
  const auto [index] = vm.ReadOperands<LoadArgument>();
  vm.Push(vm.Argument(index));
}

using StoreGlobal = Op<Opcode::ST_GLO, Operands<Reference>>;

template <>
inline void StoreGlobal::Execute(VM& vm) {
  const auto [target] = vm.ReadOperands<StoreGlobal>();
  const auto slot = vm.ResolveGlobal(target, StoreGlobal::Mnemonic);
  slot.Store(vm.RequireOperands(1).front());
}

using StoreLocal = Op<Opcode::ST_LOC, Operands<Uint32>>;

template <>
inline void StoreLocal::Execute(VM& vm) {
  const auto [index] = vm.ReadOperands<StoreLocal>();
  auto& slot = vm.Local(index);
  slot = vm.RequireOperands(1).front();
}

using StoreArgument = Op<Opcode::ST_ARG, Operands<Uint32>>;

template <>
inline void StoreArgument::Execute(VM& vm) {
  const auto [index] = vm.ReadOperands<StoreArgument>();
  auto& slot = vm.Argument(index);
  slot = vm.RequireOperands(1).front();
}

}  // namespace lama
