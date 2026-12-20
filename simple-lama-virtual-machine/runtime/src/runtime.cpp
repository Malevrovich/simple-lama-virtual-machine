#include "lama/runtime.hpp"

#include <cstddef>
#include <span>
#include <string_view>

extern "C" {
#include <gc.h>
}

#include "lama/error.hpp"
#include "lama/lama_value.hpp"

extern "C" {
extern std::size_t __gc_stack_top, __gc_stack_bottom;
void set_args(aint argc, char* argv[]);
aint Lread();
aint Lwrite(aint value);
}

namespace lama {
namespace {

struct NativeFunction {
  std::string_view name;
  std::size_t arity;
  LamaValue (*adapter)(std::span<LamaValue>);
};

LamaValue Read(std::span<LamaValue>) { return Lread(); }

LamaValue Write(std::span<LamaValue> arguments) {
  if (!IsInteger(arguments[0])) {
    throw Error("write: expected an integer");
  }
  return Lwrite(arguments[0]);
}

constexpr NativeFunction kFunctions[] = {
    {"read", 0, Read},
    {"write", 1, Write},
};

const NativeFunction& Resolve(std::string_view name) {
  for (const auto& function : kFunctions) {
    if (function.name == name) {
      return function;
    }
  }
  throw Error("CALL: unknown external function '{}'", name);
}

}  // namespace

Runtime::Runtime(std::span<LamaValue> roots, std::span<char*> arguments) {
  __init();
  // Building sysargs can trigger collection.
  PublishRoots(roots);
  set_args(static_cast<aint>(arguments.size()), arguments.data());
}

Runtime::~Runtime() { __shutdown(); }

void Runtime::PublishRoots(std::span<LamaValue> roots) noexcept {
  static_assert(sizeof(LamaValue) == sizeof(std::size_t));
  __gc_stack_top = reinterpret_cast<std::size_t>(roots.data() - 1);
  __gc_stack_bottom = reinterpret_cast<std::size_t>(roots.data() + roots.size());
}

LamaValue Runtime::Call(std::string_view name, std::span<LamaValue> arguments, std::span<LamaValue> roots) {
  const auto& function = Resolve(name);
  if (arguments.size() != function.arity) {
    throw Error("CALL: wrong argument count for '{}' (expected {}, got {})", name, function.arity, arguments.size());
  }

  PublishRoots(roots);
  return function.adapter(arguments);
}

}  // namespace lama
