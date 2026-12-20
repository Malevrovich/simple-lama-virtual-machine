#include "lama/runtime.hpp"

#include <cstddef>
#include <span>
#include <string_view>

extern "C" {
#include <gc.h>
}

#include "formatted.hpp"
#include "lama/error.hpp"
#include "lama/lama_value.hpp"
#include "lama/objects.hpp"

extern "C" {
extern void* global_sysargs;
void set_args(aint argc, char* argv[]);
aint Lread();
aint Lwrite(aint value);
void* Lstring(aint* arguments);
void* Lstringcat(aint* arguments);
void* Lsubstring(aint* arguments);
aint LmatchSubString(char* subject, char* pattern, aint position);
void* Li__Infix_4343(aint* arguments);
}

namespace lama {
namespace {

enum class Arity { Exact, AtLeast };

struct NativeFunction {
  std::string_view name;
  std::size_t required;
  Runtime::Adapter adapter;
  Arity arity = Arity::Exact;
};

LamaValue Read(std::span<LamaValue>) { return Lread(); }

LamaValue Write(std::span<LamaValue> arguments) { return Lwrite(arguments[0]); }

LamaValue Length(std::span<LamaValue> arguments) { return Llength(reinterpret_cast<void*>(arguments[0])); }

template <void* (*Function)(aint*)>
LamaValue CallWithArray(std::span<LamaValue> arguments) {
  return reinterpret_cast<LamaValue>(Function(arguments.data()));
}

LamaValue MatchSubString(std::span<LamaValue> arguments) {
  return LmatchSubString(reinterpret_cast<char*>(arguments[0]), reinterpret_cast<char*>(arguments[1]), arguments[2]);
}

constexpr NativeFunction kFunctions[] = {
    {"read", 0, Read},
    {"write", 1, Write},
    {"length", 1, Length},
    {"string", 1, CallWithArray<Lstring>},
    {"stringcat", 1, CallWithArray<Lstringcat>},
    {"substring", 3, CallWithArray<Lsubstring>},
    {"matchSubString", 3, MatchSubString},
    {"i__Infix_4343", 2, CallWithArray<Li__Infix_4343>},
    {"printf", 1, Printf, Arity::AtLeast},
    {"sprintf", 1, Sprintf, Arity::AtLeast},
    {"failure", 1, Failure, Arity::AtLeast},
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
    const bool variadic = function.arity == Arity::AtLeast;
    if (variadic ? arity < function.required : arity != function.required) {
      throw Error("{}: wrong argument count for '{}' (expected {}{}, got {})", caller, name,
                  variadic ? "at least " : "", function.required, arity);
    }
    return function.adapter;
  }
  return nullptr;
}

Runtime::GlobalAddress Runtime::TryResolveGlobal(std::string_view name) const noexcept {
  return name == "sysargs" ? &global_sysargs : nullptr;
}

}  // namespace lama
