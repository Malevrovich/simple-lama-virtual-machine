#pragma once

#include <cstddef>
#include <cstdint>
#include <string_view>
#include <tuple>

#include "lama/bytecode_reader.hpp"
#include "lama/closure_entry.hpp"
#include "lama/closures.hpp"
#include "lama/error.hpp"
#include "lama/instructions/control_flow.hpp"
#include "lama/instructions/op.hpp"
#include "lama/instructions/variables.hpp"
#include "lama/lama_value.hpp"
#include "lama/module.hpp"
#include "lama/module_table.hpp"
#include "lama/vm.hpp"

namespace lama {

enum class CaptureKind : std::uint8_t { Global = 0, Local = 1, Argument = 2, EnclosingCapture = 3 };

using BeginClosure = Op<Opcode::BEGIN_CLOSURE, Operands<Uint32, Uint32, Uint32>>;

template <>
inline void BeginClosure::Execute(VM& vm) {
  const auto [arguments, locals, captures] = vm.ReadOperands<BeginClosure>();
  vm.Begin(arguments, locals);
}

inline void RequireClosureEntry(const Module& module, std::size_t offset, std::size_t captures,
                                std::string_view command) {
  BytecodeReader entry(module.Code(), offset);
  const auto opcode = static_cast<Opcode>(entry.Read<std::uint8_t>());
  Uint32 expected = 0;
  if (opcode == BeginClosure::Code) {
    expected = std::get<2>(entry.Read<BeginClosure::Operands>());
  } else if (opcode == Begin::Code) {
    entry.Read<Begin::Operands>();
  } else {
    throw Error("{}: expected BEGIN or BEGIN_CLOSURE at code+{}, got opcode 0x{:02X}", command, offset,
                static_cast<unsigned>(opcode));
  }

  if (captures != expected) {
    throw Error("{}: function at code+{} expects {} captures, got {}", command, offset, expected, captures);
  }
}

inline LamaValue ReadCaptureSource(VM& vm) {
  auto& reader = vm.Reader();
  const auto ip = reader.IP();
  const auto kind = reader.Read<std::uint8_t>();
  switch (static_cast<CaptureKind>(kind)) {
    case CaptureKind::Global:
      return ResolveGlobal(vm, reader.Read<Reference>());
    case CaptureKind::Local:
      return vm.Local(reader.Read<Uint32>());
    case CaptureKind::Argument:
      return vm.Argument(reader.Read<Uint32>());
    case CaptureKind::EnclosingCapture: {
      const auto index = reader.Read<Uint32>();
      return ReadCapture(vm.Closure(), index);
    }
  }
  throw Error("code+{}: CLOSURE: invalid capture kind {}", ip, kind);
}

using Closure = Op<Opcode::CLOSURE>;

template <>
inline void Closure::Execute(VM& vm) {
  const auto target = vm.Reader().Read<Reference>();
  const auto count = vm.Reader().Read<Uint32>();
  if (target.IsExternal()) {
    vm.CurrentModule().RequireString(target.Offset(), "function name", Closure::Mnemonic);
  } else {
    RequireClosureEntry(vm.CurrentModule(), target.Offset(), count, Closure::Mnemonic);
  }

  static_assert(ModuleTable::kCapacity <= 256);
  vm.Push(ClosureEntry{vm.CurrentModuleIndex(), target.value}.Pack());
  for (Uint32 i = 0; i < count; ++i) {
    vm.Push(ReadCaptureSource(vm));
  }
  vm.ApplyRuntime(static_cast<std::size_t>(count) + 1, MakeClosure);
}

using LoadCapture = Op<Opcode::LD_CLO, Operands<Uint32>>;

template <>
inline void LoadCapture::Execute(VM& vm) {
  const auto [index] = vm.ReadOperands<LoadCapture>();
  vm.Push(ReadCapture(vm.Closure(), index));
}

using StoreCapture = Op<Opcode::ST_CLO, Operands<Uint32>>;

template <>
inline void StoreCapture::Execute(VM& vm) {
  const auto [index] = vm.ReadOperands<StoreCapture>();
  const auto closure = vm.Closure();
  WriteCapture(closure, index, vm.RequireOperands(1).front());
}

}  // namespace lama
