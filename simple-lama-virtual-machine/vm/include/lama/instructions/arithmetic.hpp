#pragma once

#include <cstdint>
#include <functional>
#include <span>
#include <string_view>

#include "lama/error.hpp"
#include "lama/instruction_set.hpp"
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
inline void Execute(Add, VM& vm) { ApplyIntegers(vm, std::plus<std::uint64_t>{}); }

inline void Execute(Sub, VM& vm) { ApplyIntegers(vm, std::minus<std::uint64_t>{}); }

inline void Execute(Mul, VM& vm) { ApplyIntegers(vm, std::multiplies<std::uint64_t>{}); }

inline std::int64_t RequireDivisor(std::int64_t divisor, std::string_view mnemonic) {
  if (divisor == 0) {
    throw Error("{}: division by zero", mnemonic);
  }
  return divisor;
}

inline void Execute(Div, VM& vm) {
  ApplyIntegers(vm, [](auto left, auto right) { return left / RequireDivisor(right, Div::Mnemonic); });
}

inline void Execute(Mod, VM& vm) {
  ApplyIntegers(vm, [](auto left, auto right) { return left % RequireDivisor(right, Mod::Mnemonic); });
}

inline void Execute(Lt, VM& vm) { ApplyIntegers(vm, std::less<>{}); }

inline void Execute(Le, VM& vm) { ApplyIntegers(vm, std::less_equal<>{}); }

inline void Execute(Gt, VM& vm) { ApplyIntegers(vm, std::greater<>{}); }

inline void Execute(Ge, VM& vm) { ApplyIntegers(vm, std::greater_equal<>{}); }

inline void Execute(Eq, VM& vm) {
  // Constant patterns can compare an integer with a heap reference.
  vm.Apply(2, [](std::span<const LamaValue> inputs) { return BoxInteger(inputs[0] == inputs[1]); });
}

inline void Execute(Ne, VM& vm) { ApplyIntegers(vm, std::not_equal_to<>{}); }

inline void Execute(And, VM& vm) { ApplyIntegers(vm, std::logical_and<>{}); }

inline void Execute(Or, VM& vm) { ApplyIntegers(vm, std::logical_or<>{}); }

}  // namespace lama
