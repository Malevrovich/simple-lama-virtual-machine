#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <tuple>

#include <magic_enum/magic_enum.hpp>

#include "lama/bytecode_reader.hpp"
#include "lama/error.hpp"
#include "lama/opcode.hpp"

namespace lama {

template <Opcode code, typename... Args>
struct Op {
  static constexpr auto Code = code;
  static constexpr auto Mnemonic = magic_enum::enum_name<code>();
  using Operands = std::tuple<Args...>;

  static Operands ReadOperands(BytecodeReader& reader) { return reader.Read<Operands>(); }
};

using Add = Op<Opcode::ADD>;
using Sub = Op<Opcode::SUB>;
using Mul = Op<Opcode::MUL>;
using Div = Op<Opcode::DIV>;
using Mod = Op<Opcode::MOD>;
using Lt = Op<Opcode::LT>;
using Le = Op<Opcode::LE>;
using Gt = Op<Opcode::GT>;
using Ge = Op<Opcode::GE>;
using Eq = Op<Opcode::EQ>;
using Ne = Op<Opcode::NE>;
using And = Op<Opcode::AND>;
using Or = Op<Opcode::OR>;

using Const = Op<Opcode::CONST, Int32>;
using String = Op<Opcode::STRING, Uint32>;
using BuildSexp = Op<Opcode::SEXP, Uint32, Uint32>;
using StoreElement = Op<Opcode::STA>;
using Jump = Op<Opcode::JMP, Uint32>;
using End = Op<Opcode::END>;
using Drop = Op<Opcode::DROP>;
using Dup = Op<Opcode::DUP>;
using Swap = Op<Opcode::SWAP>;
using LoadElement = Op<Opcode::ELEM>;

using LoadGlobal = Op<Opcode::LD_GLO, Reference>;
using LoadLocal = Op<Opcode::LD_LOC, Uint32>;
using LoadArgument = Op<Opcode::LD_ARG, Uint32>;
using LoadCapture = Op<Opcode::LD_CLO, Uint32>;
using StoreGlobal = Op<Opcode::ST_GLO, Reference>;
using StoreLocal = Op<Opcode::ST_LOC, Uint32>;
using StoreArgument = Op<Opcode::ST_ARG, Uint32>;
using StoreCapture = Op<Opcode::ST_CLO, Uint32>;

using JumpZero = Op<Opcode::CJMP_Z, Uint32>;
using JumpNonzero = Op<Opcode::CJMP_NZ, Uint32>;
using Begin = Op<Opcode::BEGIN, Uint32, Uint32>;
using BeginClosure = Op<Opcode::BEGIN_CLOSURE, Uint32, Uint32, Uint32>;
using Closure = Op<Opcode::CLOSURE, Reference, Uint32>;
using CallClosure = Op<Opcode::CALLC, Uint32>;
using Call = Op<Opcode::CALL, Reference, Uint32>;
using MatchTag = Op<Opcode::TAG, Uint32, Uint32>;
using MatchArray = Op<Opcode::ARRAY, Uint32>;
using Fail = Op<Opcode::FAIL, Uint32, Uint32>;
using FailKeep = Op<Opcode::FAIL_KEEP, Uint32, Uint32>;
using Line = Op<Opcode::LINE, Uint32>;

using MatchString = Op<Opcode::PATT_STR_CMP>;
using IsString = Op<Opcode::PATT_STRING>;
using IsArray = Op<Opcode::PATT_ARRAY>;
using IsSexp = Op<Opcode::PATT_SEXP>;
using IsBoxed = Op<Opcode::PATT_BOXED>;
using IsUnboxed = Op<Opcode::PATT_UNBOXED>;
using IsClosure = Op<Opcode::PATT_CLOSURE>;

using BuildArray = Op<Opcode::BARRAY, Uint32>;

template <typename... Ops>
struct InstructionSet {
  static consteval auto MakeTable(auto fallback, auto handler);
};

// clang-format off
using Instructions = InstructionSet<
    Add, Sub, Mul, Div, Mod,
    Lt, Le, Gt, Ge, Eq, Ne,
    And, Or,

    Const, String, BuildSexp,
    StoreElement,
    Jump, End,
    Drop, Dup, Swap,
    LoadElement,

    LoadGlobal, LoadLocal, LoadArgument, LoadCapture,
    StoreGlobal, StoreLocal, StoreArgument, StoreCapture,

    JumpZero, JumpNonzero,
    Begin, BeginClosure,
    Closure, CallClosure, Call,
    MatchTag, MatchArray,
    Fail, FailKeep,
    Line,

    MatchString,
    IsString, IsArray, IsSexp,
    IsBoxed, IsUnboxed, IsClosure,

    BuildArray
>;
// clang-format on

template <typename... Ops>
consteval auto InstructionSet<Ops...>::MakeTable(auto fallback, auto handler) {
  constexpr std::array codes{Ops::Code...};
  static_assert(((std::ranges::count(codes, Ops::Code) == 1) && ...), "duplicate opcode in instruction list");

  std::array<decltype(fallback), 256> table{};
  table.fill(fallback);
  ((table[static_cast<std::uint8_t>(Ops::Code)] = handler(Ops{})), ...);
  return table;
}

[[noreturn]] inline void ThrowInvalidOpcode(std::size_t offset, Opcode opcode) {
  if (opcode == Opcode::END_OF_FILE) {
    throw Error("code+{}: unexpected EOF inside a function", offset);
  }
  throw Error("code+{}: unknown or unsupported opcode 0x{:02X}", offset, static_cast<unsigned>(opcode));
}

}  // namespace lama
