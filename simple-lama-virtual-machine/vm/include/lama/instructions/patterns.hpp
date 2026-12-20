#pragma once

#include <span>

#include "lama/bytecode_reader.hpp"
#include "lama/instructions/op.hpp"
#include "lama/lama_value.hpp"
#include "lama/module.hpp"
#include "lama/objects.hpp"
#include "lama/patterns.hpp"
#include "lama/vm.hpp"

namespace lama {

template <auto Predicate>
void ApplyPattern(VM& vm, auto... args) {
  vm.Apply(1, [=](std::span<const LamaValue> inputs) {
    return Predicate(reinterpret_cast<void*>(inputs.front()), args...);
  });
}

using MatchTag = Op<Opcode::TAG, Operands<Uint32, Uint32>>;

template <>
inline void MatchTag::Execute(VM& vm) {
  const auto [offset, fields] = vm.ReadOperands<MatchTag>();
  const auto name = vm.CurrentModule().RequireString(offset, "tag", MatchTag::Mnemonic);
  ApplyPattern<Btag>(vm, TagHash(name.data()), BoxInteger(fields));
}

using MatchArray = Op<Opcode::ARRAY, Operands<Uint32>>;

template <>
inline void MatchArray::Execute(VM& vm) {
  const auto [length] = vm.ReadOperands<MatchArray>();
  ApplyPattern<Barray_patt>(vm, BoxInteger(length));
}

using Fail = Op<Opcode::FAIL, Operands<Uint32, Uint32>>;

template <>
inline void Fail::Execute(VM& vm) {
  const auto [line, column] = vm.ReadOperands<Fail>();
  MatchFailure(vm.Pop(), vm.CurrentModule().Name(), line, column);
}

using FailKeep = Op<Opcode::FAIL_KEEP, Operands<Uint32, Uint32>>;

template <>
inline void FailKeep::Execute(VM& vm) {
  const auto [line, column] = vm.ReadOperands<FailKeep>();
  MatchFailure(vm.RequireOperands(1).front(), vm.CurrentModule().Name(), line, column);
}

using MatchString = Op<Opcode::PATT_STR_CMP, Operands<>>;

template <>
inline void MatchString::Execute(VM& vm) {
  vm.Apply(2, MatchesString);
}

using IsString = Op<Opcode::PATT_STRING, Operands<>>;

template <>
inline void IsString::Execute(VM& vm) {
  ApplyPattern<Bstring_tag_patt>(vm);
}

using IsArray = Op<Opcode::PATT_ARRAY, Operands<>>;

template <>
inline void IsArray::Execute(VM& vm) {
  ApplyPattern<Barray_tag_patt>(vm);
}

using IsSexp = Op<Opcode::PATT_SEXP, Operands<>>;

template <>
inline void IsSexp::Execute(VM& vm) {
  ApplyPattern<Bsexp_tag_patt>(vm);
}

using IsBoxed = Op<Opcode::PATT_BOXED, Operands<>>;

template <>
inline void IsBoxed::Execute(VM& vm) {
  ApplyPattern<Bboxed_patt>(vm);
}

using IsUnboxed = Op<Opcode::PATT_UNBOXED, Operands<>>;

template <>
inline void IsUnboxed::Execute(VM& vm) {
  ApplyPattern<Bunboxed_patt>(vm);
}

using IsClosure = Op<Opcode::PATT_CLOSURE, Operands<>>;

template <>
inline void IsClosure::Execute(VM& vm) {
  ApplyPattern<Bclosure_tag_patt>(vm);
}

}  // namespace lama
