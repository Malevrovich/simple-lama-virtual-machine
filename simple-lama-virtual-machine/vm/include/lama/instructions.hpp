#pragma once

#include <cstdint>
#include <tuple>

#include <magic_enum/magic_enum.hpp>

#include "lama/bytecode_reader.hpp"
#include "lama/error.hpp"
#include "lama/vm.hpp"

namespace lama {

enum class Opcode : std::uint8_t {
  CONST = 0x10,
  END = 0x16,
  BEGIN = 0x52,
  CLOSURE = 0x54,
  CALL = 0x56,
  LINE = 0x5B,
};

template <typename... Ts>
using Operands = std::tuple<Ts...>;

template <Opcode code, typename Args = void>
struct Op {
  static constexpr auto Code = code;
  static constexpr auto Mnemonic = magic_enum::enum_name<code>();
  using Operands = Args;

  static void Execute(VM& vm);
};

using Const = Op<Opcode::CONST, Operands<Int32>>;
using End = Op<Opcode::END, Operands<>>;
using Begin = Op<Opcode::BEGIN, Operands<Uint32, Uint32>>;
using Closure = Op<Opcode::CLOSURE>;
using Call = Op<Opcode::CALL, Operands<Reference, Uint32>>;
using Line = Op<Opcode::LINE, Operands<Uint32>>;

template <>
inline void Const::Execute(VM& vm) {
  vm.ReadOperands<Const>();
}

template <>
inline void End::Execute(VM& vm) {
  vm.ReadOperands<End>();
}

template <>
inline void Begin::Execute(VM& vm) {
  vm.ReadOperands<Begin>();
}

template <>
inline void Closure::Execute(VM& vm) {
  auto& reader = vm.Reader();
  reader.Read<Reference>();
  const auto count = reader.Read<Uint32>();

  for (Uint32 i = 0; i < count; ++i) {
    const auto ip = reader.IP();
    const auto kind = reader.Read<std::uint8_t>();
    if (kind == 0) {
      // Global captures can refer to an external name.
      reader.Read<Reference>();
    } else if (kind <= 3) {
      reader.Read<Uint32>();
    } else {
      throw Error("code+{}: {}: invalid capture kind {}", ip, Mnemonic, kind);
    }
  }
}

template <>
inline void Call::Execute(VM& vm) {
  vm.ReadOperands<Call>();
}

template <>
inline void Line::Execute(VM& vm) {
  vm.ReadOperands<Line>();
}

}  // namespace lama
