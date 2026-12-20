#pragma once

#include <cstddef>
#include <span>

#include "lama/bytecode_reader.hpp"
#include "lama/instructions/op.hpp"
#include "lama/lama_value.hpp"
#include "lama/objects.hpp"
#include "lama/vm.hpp"

namespace lama {

using BuildArray = Op<Opcode::BARRAY, Operands<Uint32>>;

template <>
inline void BuildArray::Execute(VM& vm) {
  const auto [count] = vm.ReadOperands<BuildArray>();
  vm.ApplyRuntime(count, BuildFromStack<Barray>);
}

using String = Op<Opcode::STRING, Operands<Uint32>>;

template <>
inline void String::Execute(VM& vm) {
  const auto [offset] = vm.ReadOperands<String>();
  const auto literal = vm.CurrentModule().RequireString(offset, "literal", String::Mnemonic);
  vm.ApplyRuntime(0, [literal](std::span<LamaValue>) { return MakeString(literal.data()); });
}

using BuildSexp = Op<Opcode::SEXP, Operands<Uint32, Uint32>>;

template <>
inline void BuildSexp::Execute(VM& vm) {
  const auto [offset, count] = vm.ReadOperands<BuildSexp>();
  const auto name = vm.CurrentModule().RequireString(offset, "tag", BuildSexp::Mnemonic);

  // Report underflow in fields, before adding the trailing tag required by Bsexp.
  vm.RequireOperands(count);
  vm.Push(TagHash(name.data()));
  vm.ApplyRuntime(static_cast<std::size_t>(count) + 1, BuildFromStack<Bsexp>);
}

using LoadElement = Op<Opcode::ELEM, Operands<>>;

template <>
inline void LoadElement::Execute(VM& vm) {
  vm.Apply(2, ReadElement);
}

using StoreElement = Op<Opcode::STA, Operands<>>;

template <>
inline void StoreElement::Execute(VM& vm) {
  vm.Apply(3, WriteElement);
}

}  // namespace lama
