#pragma once

#include <tuple>

#include <magic_enum/magic_enum.hpp>

#include "lama/opcode.hpp"  // IWYU pragma: export

namespace lama {

class VM;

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
