#pragma once

#include "lama/bytecode_reader.hpp"
#include "lama/error.hpp"
#include "lama/instructions/op.hpp"
#include "lama/lama_value.hpp"
#include "lama/module.hpp"
#include "lama/vm.hpp"

namespace lama {

inline LamaValue& ResolveGlobal(VM& vm, Reference reference) {
  if (!reference.external) {
    return vm.Global(reference.offset);
  }

  const auto name = vm.CurrentModule().StringAt(reference.offset);
  if (!name) {
    throw Error("global name offset {} outside string table", reference.offset);
  }
  throw Error("unsupported external global '{}'", *name);
}

using LoadGlobal = Op<Opcode::LD_GLO, Operands<Reference>>;

template <>
inline void LoadGlobal::Execute(VM& vm) {
  const auto [source] = vm.ReadOperands<LoadGlobal>();
  vm.Push(ResolveGlobal(vm, source));
}

using StoreGlobal = Op<Opcode::ST_GLO, Operands<Reference>>;

template <>
inline void StoreGlobal::Execute(VM& vm) {
  const auto [target] = vm.ReadOperands<StoreGlobal>();
  auto& slot = ResolveGlobal(vm, target);
  slot = vm.RequireOperands(1).front();
}

}  // namespace lama
