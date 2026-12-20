#pragma once

#include <cstdint>
#include <functional>
#include <span>
#include <string_view>

#include "lama/error.hpp"
#include "lama/instructions/op.hpp"
#include "lama/lama_value.hpp"
#include "lama/vm.hpp"

namespace lama {

template <typename Operation>
void ApplyIntegers(VM& vm, Operation operation) {
  vm.Apply(2, [operation](std::span<const LamaValue> inputs) {
    const auto left = UnboxInteger(inputs[0]);
    const auto right = UnboxInteger(inputs[1]);
    return BoxInteger(static_cast<std::int64_t>(operation(left, right)));
  });
}

// Unsigned arithmetic wraps safely. Boxing keeps the low 63 bits.
using Add = Op<Opcode::ADD, Operands<>>;

template <>
inline void Add::Execute(VM& vm) {
  ApplyIntegers(vm, std::plus<std::uint64_t>{});
}

using Sub = Op<Opcode::SUB, Operands<>>;

template <>
inline void Sub::Execute(VM& vm) {
  ApplyIntegers(vm, std::minus<std::uint64_t>{});
}

using Mul = Op<Opcode::MUL, Operands<>>;

template <>
inline void Mul::Execute(VM& vm) {
  ApplyIntegers(vm, std::multiplies<std::uint64_t>{});
}

inline std::int64_t RequireDivisor(std::int64_t divisor, std::string_view mnemonic) {
  if (divisor == 0) {
    throw Error("{}: division by zero", mnemonic);
  }
  return divisor;
}

using Div = Op<Opcode::DIV, Operands<>>;

template <>
inline void Div::Execute(VM& vm) {
  ApplyIntegers(vm, [](auto left, auto right) { return left / RequireDivisor(right, Mnemonic); });
}

using Mod = Op<Opcode::MOD, Operands<>>;

template <>
inline void Mod::Execute(VM& vm) {
  ApplyIntegers(vm, [](auto left, auto right) { return left % RequireDivisor(right, Mnemonic); });
}

using Lt = Op<Opcode::LT, Operands<>>;

template <>
inline void Lt::Execute(VM& vm) {
  ApplyIntegers(vm, std::less<>{});
}

using Le = Op<Opcode::LE, Operands<>>;

template <>
inline void Le::Execute(VM& vm) {
  ApplyIntegers(vm, std::less_equal<>{});
}

using Gt = Op<Opcode::GT, Operands<>>;

template <>
inline void Gt::Execute(VM& vm) {
  ApplyIntegers(vm, std::greater<>{});
}

using Ge = Op<Opcode::GE, Operands<>>;

template <>
inline void Ge::Execute(VM& vm) {
  ApplyIntegers(vm, std::greater_equal<>{});
}

using Eq = Op<Opcode::EQ, Operands<>>;

template <>
inline void Eq::Execute(VM& vm) {
  // Constant patterns can compare an integer with a heap reference.
  vm.Apply(2, [](std::span<const LamaValue> inputs) { return BoxInteger(inputs[0] == inputs[1]); });
}

using Ne = Op<Opcode::NE, Operands<>>;

template <>
inline void Ne::Execute(VM& vm) {
  ApplyIntegers(vm, std::not_equal_to<>{});
}

using And = Op<Opcode::AND, Operands<>>;

template <>
inline void And::Execute(VM& vm) {
  ApplyIntegers(vm, std::logical_and<>{});
}

using Or = Op<Opcode::OR, Operands<>>;

template <>
inline void Or::Execute(VM& vm) {
  ApplyIntegers(vm, std::logical_or<>{});
}

}  // namespace lama
