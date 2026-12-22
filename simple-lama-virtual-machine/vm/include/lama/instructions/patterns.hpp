#pragma once

#include <span>

#include "lama/instruction_set.hpp"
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

inline void Execute(MatchTag op, VM& vm) {
  const auto [offset, fields] = op.ReadOperands(vm.Reader());
  const auto name = vm.CurrentModule().RequireString(offset, "tag", op.Mnemonic);
  ApplyPattern<Btag>(vm, TagHash(name.data()), BoxInteger(fields));
}

inline void Execute(MatchArray op, VM& vm) {
  const auto [length] = op.ReadOperands(vm.Reader());
  ApplyPattern<Barray_patt>(vm, BoxInteger(length));
}

inline void Execute(Fail op, VM& vm) {
  const auto [line, column] = op.ReadOperands(vm.Reader());
  MatchFailure(vm.Pop(), vm.CurrentModule().Name(), line, column);
}

inline void Execute(FailKeep op, VM& vm) {
  const auto [line, column] = op.ReadOperands(vm.Reader());
  MatchFailure(vm.RequireOperands(1).front(), vm.CurrentModule().Name(), line, column);
}

inline void Execute(MatchString, VM& vm) { vm.Apply(2, MatchesString); }

inline void Execute(IsString, VM& vm) { ApplyPattern<Bstring_tag_patt>(vm); }

inline void Execute(IsArray, VM& vm) { ApplyPattern<Barray_tag_patt>(vm); }

inline void Execute(IsSexp, VM& vm) { ApplyPattern<Bsexp_tag_patt>(vm); }

inline void Execute(IsBoxed, VM& vm) { ApplyPattern<Bboxed_patt>(vm); }

inline void Execute(IsUnboxed, VM& vm) { ApplyPattern<Bunboxed_patt>(vm); }

inline void Execute(IsClosure, VM& vm) { ApplyPattern<Bclosure_tag_patt>(vm); }

}  // namespace lama
