#pragma once

#include <cstdint>
#include <tuple>

#include <magic_enum/magic_enum.hpp>

namespace lama {

class VM;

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

}  // namespace lama
