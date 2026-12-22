#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string_view>

#include "lama/bytecode_reader.hpp"
#include "lama/error.hpp"
#include "lama/instruction_set.hpp"
#include "lama/module.hpp"
#include "lama/opcode.hpp"

namespace lama {

inline bool IsFunctionEntry(Opcode opcode) noexcept { return opcode == Begin::Code || opcode == BeginClosure::Code; }

inline BytecodeReader JumpTarget(const Module& module, std::size_t offset, std::string_view command) {
  const auto code = module.Code();
  const BytecodeReader target(code, offset);
  const auto opcode = static_cast<Opcode>(code[offset]);
  if (IsFunctionEntry(opcode) || opcode == Opcode::END_OF_FILE) {
    throw Error("{}: invalid jump target code+{} (opcode 0x{:02X})", command, offset, static_cast<unsigned>(opcode));
  }
  return target;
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

inline void RequireClosureEntry(const Module& module, std::size_t offset, std::size_t captures,
                                std::string_view command) {
  BytecodeReader entry(module.CodeWithoutEof(), offset);
  const auto opcode = static_cast<Opcode>(entry.Read<std::uint8_t>());
  Uint32 expected = 0;
  if (opcode == BeginClosure::Code) {
    const auto [arguments, locals, count] = BeginClosure::ReadOperands(entry);
    expected = count;
  } else if (opcode == Begin::Code) {
    Begin::ReadOperands(entry);
  } else {
    throw Error("{}: expected BEGIN or BEGIN_CLOSURE at code+{}, got opcode 0x{:02X}", command, offset,
                static_cast<unsigned>(opcode));
  }

  if (captures != expected) {
    throw Error("{}: capture count mismatch for function at code+{} (expected {}, got {})", command, offset, expected,
                captures);
  }
}

inline std::optional<std::size_t> CheckClosureTarget(const Module& module, Reference target, Uint32 captures) {
  if (target.IsExternal()) {
    module.CheckStringOffset(target.Offset(), "function name", Closure::Mnemonic);
    return std::nullopt;
  }
  RequireClosureEntry(module, target.Offset(), captures, Closure::Mnemonic);
  return target.Offset();
}

}  // namespace lama
