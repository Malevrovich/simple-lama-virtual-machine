#include "lama/bytecode.hpp"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <ostream>
#include <span>
#include <string_view>
#include <tuple>

#include <magic_enum/magic_enum.hpp>

#include "lama/bytecode_reader.hpp"
#include "lama/capture.hpp"
#include "lama/error.hpp"
#include "lama/instruction_set.hpp"
#include "lama/module.hpp"
#include "lama/opcode.hpp"
#include "lama/targets.hpp"

namespace lama {
namespace {

void CheckGlobal(const Module& module, Reference reference, std::string_view mnemonic) {
  if (reference.IsExternal()) {
    module.CheckStringOffset(reference.Offset(), "global name", mnemonic);
  } else {
    module.CheckGlobalIndex(reference.Offset());
  }
}

std::optional<std::size_t> CheckCallTarget(const Module& module, Reference target) {
  if (target.IsExternal()) {
    module.CheckStringOffset(target.Offset(), "function name", Call::Mnemonic);
    return std::nullopt;
  }
  RequireBegin(module, target.Offset());
  return target.Offset();
}

std::optional<std::size_t> DecodeClosure(const Module& module, BytecodeReader& reader, Reference target,
                                         Uint32 captures) {
  const auto offset = CheckClosureTarget(module, target, captures);
  ReadCaptures(reader, captures, [&](Capture capture) {
    if (capture.kind == CaptureKind::Global) {
      CheckGlobal(module, Reference{capture.index}, Closure::Mnemonic);
    }
  });
  return offset;
}

constexpr Continuation ContinuationFor(Opcode op) {
  if (op == Opcode::CALL || op == Opcode::CALLC) {
    return Continuation::ReturnAddress;
  }
  if (op == Opcode::JMP || op == Opcode::END || op == Opcode::FAIL || op == Opcode::FAIL_KEEP) {
    return Continuation::None;
  }
  return Continuation::Fallthrough;
}

template <typename Command>
Instruction Decode(const Module& module, BytecodeReader& reader) {
  constexpr auto op = Command::Code;
  const auto operands = Command::ReadOperands(reader);
  std::optional<std::size_t> target;
  if constexpr (op == Opcode::JMP || op == Opcode::CJMP_Z || op == Opcode::CJMP_NZ) {
    const auto [offset] = operands;
    target = JumpTarget(module, offset, Command::Mnemonic).IP();
  } else if constexpr (op == Opcode::CALL) {
    const auto [function, arguments] = operands;
    target = CheckCallTarget(module, function);
  } else if constexpr (op == Opcode::CLOSURE) {
    const auto [function, captures] = operands;
    target = DecodeClosure(module, reader, function, captures);
  } else if constexpr (op == Opcode::LD_GLO || op == Opcode::ST_GLO) {
    const auto [reference] = operands;
    CheckGlobal(module, reference, Command::Mnemonic);
  } else if constexpr (op == Opcode::STRING || op == Opcode::TAG || op == Opcode::SEXP) {
    module.CheckStringOffset(std::get<0>(operands), op == Opcode::STRING ? "literal" : "tag", Command::Mnemonic);
  }

  return {reader.IP(), target, ContinuationFor(op)};
}

Int32 OperandValue(Reference reference) { return reference.value; }

template <typename Operand>
Operand OperandValue(Operand value) {
  return value;
}

template <typename Command>
void Print(std::ostream& out, BytecodeReader& reader) {
  out << Command::Mnemonic;
  const auto operands = Command::ReadOperands(reader);
  std::apply([&out]<typename... Args>(Args... args) { ((out << ' ' << OperandValue(args)), ...); }, operands);
  if constexpr (Command::Code == Opcode::CLOSURE) {
    const auto [target, captures] = operands;
    ReadCaptures(reader, captures, [&](Capture capture) {
      out << ' ' << magic_enum::enum_name(capture.kind) << '(' << capture.index << ')';
    });
  }
}

struct Format {
  Instruction (*decode)(const Module&, BytecodeReader&);
  void (*print)(std::ostream&, BytecodeReader&);
};

const Format& ReadFormat(BytecodeReader& reader) {
  static constexpr auto formats = Instructions::MakeTable(
      Format{}, []<typename Command>(Command) { return Format{Decode<Command>, Print<Command>}; });
  const auto offset = reader.IP();
  const auto opcode = reader.Read<std::uint8_t>();
  const auto& format = formats[opcode];
  if (!format.decode) {
    ThrowInvalidOpcode(offset, static_cast<Opcode>(opcode));
  }
  return format;
}

void CheckContinuation(std::span<const std::byte> code, std::size_t offset) {
  if (offset == code.size()) {
    throw Error("missing continuation before EOF");
  }
  if (IsFunctionEntry(static_cast<Opcode>(code[offset]))) {
    throw Error("continuation points to function entry at code+{}", offset);
  }
}

}  // namespace

Instruction Bytecode::Read(std::size_t offset) const {
  const auto code = Bytes();
  BytecodeReader reader(code, offset);
  const auto& format = ReadFormat(reader);
  try {
    const auto instruction = format.decode(module_, reader);
    if (instruction.continuation != Continuation::None) {
      CheckContinuation(code, instruction.end);
    }
    return instruction;
  } catch (const Error& error) {
    throw Error("instruction at code+{}: {}", offset, error.what());
  }
}

void PrintSequence(std::ostream& out, std::span<const std::byte> bytes) {
  BytecodeReader reader(bytes);
  while (reader.IP() < bytes.size()) {
    if (reader.IP() != 0) {
      out << " | ";
    }
    ReadFormat(reader).print(out, reader);
  }
}

}  // namespace lama
