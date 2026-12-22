#pragma once

#include "lama/instruction_set.hpp"
#include "lama/vm.hpp"

namespace lama {

inline void Execute(LoadGlobal op, VM& vm) {
  const auto [source] = op.ReadOperands(vm.Reader());
  vm.Push(vm.ResolveGlobal(source, op.Mnemonic).Load());
}

inline void Execute(LoadLocal op, VM& vm) {
  const auto [index] = op.ReadOperands(vm.Reader());
  vm.Push(vm.Local(index));
}

inline void Execute(LoadArgument op, VM& vm) {
  const auto [index] = op.ReadOperands(vm.Reader());
  vm.Push(vm.Argument(index));
}

inline void Execute(StoreGlobal op, VM& vm) {
  const auto [target] = op.ReadOperands(vm.Reader());
  const auto slot = vm.ResolveGlobal(target, op.Mnemonic);
  slot.Store(vm.RequireOperands(1).front());
}

inline void Execute(StoreLocal op, VM& vm) {
  const auto [index] = op.ReadOperands(vm.Reader());
  auto& slot = vm.Local(index);
  slot = vm.RequireOperands(1).front();
}

inline void Execute(StoreArgument op, VM& vm) {
  const auto [index] = op.ReadOperands(vm.Reader());
  auto& slot = vm.Argument(index);
  slot = vm.RequireOperands(1).front();
}

}  // namespace lama
