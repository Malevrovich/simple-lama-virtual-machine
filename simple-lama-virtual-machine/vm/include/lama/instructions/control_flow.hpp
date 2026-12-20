#pragma once

#include <cstddef>

#include "lama/bytecode_reader.hpp"
#include "lama/error.hpp"
#include "lama/instructions/op.hpp"
#include "lama/lama_value.hpp"
#include "lama/module.hpp"
#include "lama/vm.hpp"

namespace lama {

template <typename Instruction>
BytecodeReader ReadJumpTarget(VM& vm) {
  const auto [offset] = vm.ReadOperands<Instruction>();
  const auto code = vm.CurrentModule().Code();
  const BytecodeReader target(code, offset);
  const auto opcode = static_cast<Opcode>(code[offset]);
  if (opcode == Opcode::BEGIN || opcode == Opcode::BEGIN_CLOSURE || opcode == Opcode::END_OF_FILE) {
    throw Error("{}: invalid jump target code+{} (opcode 0x{:02X})", Instruction::Mnemonic, offset,
                static_cast<unsigned>(opcode));
  }
  return target;
}

using Jump = Op<Opcode::JMP, Operands<Uint32>>;

template <>
inline void Jump::Execute(VM& vm) {
  vm.Reader() = ReadJumpTarget<Jump>(vm);
}

using JumpZero = Op<Opcode::CJMP_Z, Operands<Uint32>>;

template <>
inline void JumpZero::Execute(VM& vm) {
  const auto target = ReadJumpTarget<JumpZero>(vm);
  if (UnboxInteger(vm.Pop()) == 0) {
    vm.Reader() = target;
  }
}

using JumpNonzero = Op<Opcode::CJMP_NZ, Operands<Uint32>>;

template <>
inline void JumpNonzero::Execute(VM& vm) {
  const auto target = ReadJumpTarget<JumpNonzero>(vm);
  if (UnboxInteger(vm.Pop()) != 0) {
    vm.Reader() = target;
  }
}

using Begin = Op<Opcode::BEGIN, Operands<Uint32, Uint32>>;

template <>
inline void Begin::Execute(VM& vm) {
  const auto [arguments, locals] = vm.ReadOperands<Begin>();
  vm.Begin(arguments, locals);
}

inline void RequireBegin(const Module& module, std::size_t ip) {
  const auto code = module.Code();
  if (ip >= code.size()) {
    throw Error("function entry code+{} outside code section ({} bytes)", ip, code.size());
  }
  if (code[ip] != static_cast<std::byte>(Begin::Code)) {
    throw Error("code+{}: expected BEGIN, got opcode 0x{:02X}", ip, std::to_integer<unsigned>(code[ip]));
  }
}

using End = Op<Opcode::END, Operands<>>;

template <>
inline void End::Execute(VM& vm) {
  vm.Return();
}

template <typename Instruction>
void Invoke(VM& vm, Reference target, Uint32 arguments) {
  constexpr bool has_closure = Instruction::Code == Opcode::CALLC;
  const auto& module = vm.CurrentModule();
  const auto code = module.Code();
  const auto resume = vm.Reader().IP();
  if (resume >= code.size() || code[resume] == static_cast<std::byte>(Opcode::END_OF_FILE)) {
    throw Error("{}: missing return instruction at code+{}", Instruction::Mnemonic, resume);
  }

  if (target.IsExternal()) {
    const auto name = vm.RequireString(target.Offset(), has_closure ? "CALLC: function name" : "CALL: function name");
    return vm.CallExternal(name, arguments, has_closure);
  }

  // CLOSURE already checked its entry, and STA cannot replace it.
  if constexpr (!has_closure) {
    RequireBegin(module, target.Offset());
  }
  vm.Call(module, target.Offset(), arguments, has_closure);
}

using Call = Op<Opcode::CALL, Operands<Reference, Uint32>>;

template <>
inline void Call::Execute(VM& vm) {
  const auto [target, arguments] = vm.ReadOperands<Call>();
  Invoke<Call>(vm, target, arguments);
}

using Line = Op<Opcode::LINE, Operands<Uint32>>;

template <>
inline void Line::Execute(VM& vm) {
  const auto [line] = vm.ReadOperands<Line>();
  vm.SetLine(line);
}

}  // namespace lama
