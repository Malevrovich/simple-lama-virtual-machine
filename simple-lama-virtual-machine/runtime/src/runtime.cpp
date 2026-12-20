#include "lama/runtime.hpp"

#include <cstddef>
#include <span>
#include <string_view>

extern "C" {
#include <gc.h>
}

#include "lama/error.hpp"
#include "lama/lama_value.hpp"
#include "lama/objects.hpp"

extern "C" {
extern void* global_sysargs;
void set_args(aint argc, char* argv[]);
aint Lread();
aint Lwrite(aint value);
}

namespace lama {
namespace {

struct NativeFunction {
  std::string_view name;
  std::size_t arity;
  Runtime::Adapter adapter;
};

LamaValue Read(std::span<LamaValue>) { return Lread(); }

LamaValue Write(std::span<LamaValue> arguments) {
  if (!IsInteger(arguments[0])) {
    throw Error("write: expected an integer");
  }
  return Lwrite(arguments[0]);
}

LamaValue Length(std::span<LamaValue> arguments) { return ObjectLength(arguments[0]); }

constexpr NativeFunction kFunctions[] = {
    {"read", 0, Read},
    {"write", 1, Write},
    {"length", 1, Length},
};

}  // namespace

Runtime::Runtime(std::span<LamaValue> roots, std::span<char*> arguments) {
  __init();
  // Building sysargs can trigger collection.
  PublishRoots(roots);
  set_args(static_cast<aint>(arguments.size()), arguments.data());
}

Runtime::~Runtime() { __shutdown(); }

Runtime::Adapter Runtime::TryResolveFunction(std::string_view name, std::size_t arity, std::string_view caller) const {
  for (const auto& function : kFunctions) {
    if (function.name != name) {
      continue;
    }
    if (arity != function.arity) {
      throw Error("{}: wrong argument count for '{}' (expected {}, got {})", caller, name, function.arity, arity);
    }
    return function.adapter;
  }
  return nullptr;
}

Runtime::GlobalAddress Runtime::TryResolveGlobal(std::string_view name) const noexcept {
  return name == "sysargs" ? &global_sysargs : nullptr;
}

}  // namespace lama
