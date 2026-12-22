#pragma once

#include "lama/bytecode_reader.hpp"
#include "lama/instruction_set.hpp"
#include "lama/lama_value.hpp"
#include "lama/targets.hpp"
#include "lama/vm.hpp"

namespace lama {

BytecodeReader ReadJumpTarget(auto op, VM& vm) {
  const auto [offset] = op.ReadOperands(vm.Reader());
  return JumpTarget(vm.CurrentModule(), offset, op.Mnemonic);
}

inline void Execute(Jump op, VM& vm) { vm.Reader() = ReadJumpTarget(op, vm); }

inline void Execute(JumpZero op, VM& vm) {
  const auto target = ReadJumpTarget(op, vm);
  if (UnboxInteger(vm.Pop()) == 0) {
    vm.Reader() = target;
  }
}

inline void Execute(JumpNonzero op, VM& vm) {
  const auto target = ReadJumpTarget(op, vm);
  if (UnboxInteger(vm.Pop()) != 0) {
    vm.Reader() = target;
  }
}

inline void Execute(Begin op, VM& vm) {
  const auto [arguments, locals] = op.ReadOperands(vm.Reader());
  vm.Begin(arguments, locals);
}

inline void Execute(End, VM& vm) { vm.Return(); }

inline void Execute(Line op, VM& vm) {
  const auto [line] = op.ReadOperands(vm.Reader());
  vm.SetLine(line);
}

}  // namespace lama
