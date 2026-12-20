#include "lama/runtime.hpp"

#include <bit>
#include <cstddef>
#include <span>
#include <string_view>
#include <utility>

extern "C" {
#include <gc.h>
#include <regex.h>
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
void* LmakeArray(aint length);
void* LmakeString(aint length);
void* Lclone(aint* arguments);
void* Lfst(void* value);
void* Lsnd(void* value);
aint Lcompare(void* left, void* right);
aint LflatCompare(void* left, void* right);
aint LcompareTags(void* left, void* right);
aint Lhash(void* value);
aint Ls__Infix_43(void* left, void* right);
void* Ls__Infix_58(void** arguments);
aint Lrandom(aint range);
regex_t* Lregexp(char* pattern);
aint LregexpMatch(regex_t* pattern, char* subject, aint position);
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

template <typename Result, typename... Args>
constexpr std::size_t ArityOf(Result (*)(Args...)) {
  return sizeof...(Args);
}

// Each argument and the result occupy one Lama word, including opaque runtime pointers.
template <typename Result, typename... Args, std::size_t... I>
LamaValue CallDirect(Result (*function)(Args...), std::span<LamaValue> arguments, std::index_sequence<I...>) {
  return std::bit_cast<LamaValue>(function(std::bit_cast<Args>(arguments[I])...));
}

template <auto Function>
constexpr NativeFunction Direct(std::string_view name) {
  constexpr auto count = ArityOf(Function);
  return {name, count, [](std::span<LamaValue> arguments) {
            return CallDirect(Function, arguments, std::make_index_sequence<count>{});
          }};
}

template <void* (*Function)(aint*)>
LamaValue CallWithArray(std::span<LamaValue> arguments) {
  return reinterpret_cast<LamaValue>(Function(arguments.data()));
}

LamaValue Cons(std::span<LamaValue> arguments) {
  void* fields[] = {reinterpret_cast<void*>(arguments[0]), reinterpret_cast<void*>(arguments[1])};
  return reinterpret_cast<LamaValue>(Ls__Infix_58(fields));
}

constexpr NativeFunction kFunctions[] = {
    Direct<Lread>("read"),
    Direct<Lwrite>("write"),
    Direct<Llength>("length"),
    {"string", 1, CallWithArray<Lstring>},
    {"stringcat", 1, CallWithArray<Lstringcat>},
    {"substring", 3, CallWithArray<Lsubstring>},
    Direct<LmatchSubString>("matchSubString"),
    {"i__Infix_4343", 2, CallWithArray<Li__Infix_4343>},
    Direct<LmakeArray>("makeArray"),
    Direct<LmakeString>("makeString"),
    {"clone", 1, CallWithArray<Lclone>},
    Direct<Lfst>("fst"),
    Direct<Lsnd>("snd"),
    Direct<Lcompare>("compare"),
    Direct<LflatCompare>("flatCompare"),
    Direct<LcompareTags>("compareTags"),
    Direct<Lhash>("hash"),
    Direct<LkindOf>("kindOf"),
    Direct<Ls__Infix_43>("s__Infix_43"),
    {"s__Infix_58", 2, Cons},
    Direct<Lrandom>("random"),
    Direct<Lregexp>("regexp"),
    Direct<LregexpMatch>("regexpMatch"),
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
