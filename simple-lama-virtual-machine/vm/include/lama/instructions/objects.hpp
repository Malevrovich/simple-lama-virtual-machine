#pragma once

#include <cstddef>
#include <span>

#include "lama/instruction_set.hpp"
#include "lama/lama_value.hpp"
#include "lama/module.hpp"
#include "lama/objects.hpp"
#include "lama/vm.hpp"

namespace lama {

inline void Execute(BuildArray op, VM& vm) {
  const auto [count] = op.ReadOperands(vm.Reader());
  vm.ApplyRuntime(count, BuildFromStack<Barray>);
}

inline void Execute(String op, VM& vm) {
  const auto [offset] = op.ReadOperands(vm.Reader());
  const auto literal = vm.CurrentModule().RequireString(offset, "literal", op.Mnemonic);
  vm.ApplyRuntime(0, [literal](std::span<LamaValue>) { return MakeString(literal.data()); });
}

inline void Execute(BuildSexp op, VM& vm) {
  const auto [offset, count] = op.ReadOperands(vm.Reader());
  const auto name = vm.CurrentModule().RequireString(offset, "tag", op.Mnemonic);

  // Report underflow in fields, before adding the trailing tag required by Bsexp.
  vm.RequireOperands(count);
  vm.Push(TagHash(name.data()));
  vm.ApplyRuntime(static_cast<std::size_t>(count) + 1, BuildFromStack<Bsexp>);
}

inline void Execute(LoadElement, VM& vm) { vm.Apply(2, ReadElement); }

inline void Execute(StoreElement, VM& vm) { vm.Apply(3, WriteElement); }

}  // namespace lama
