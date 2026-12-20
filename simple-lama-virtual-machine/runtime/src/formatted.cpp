#include "formatted.hpp"

#include <array>
#include <cstddef>
#include <span>
#include <string_view>
#include <type_traits>

#include <ffi.h>

#include "lama/error.hpp"
#include "lama/lama_value.hpp"

extern "C" {
void Bprintf(char* format, ...);
void* Bsprintf(char* format, ...);
[[noreturn]] void failure(char* format, ...);
}

namespace lama {
namespace {

constexpr std::size_t kMaxArguments = 256;

// All three adapters share this buffer for the duration of a synchronous call.
struct FormatBuffer {
  std::array<ffi_type*, kMaxArguments> types;
  std::array<void*, kMaxArguments> addresses;
  std::array<LamaValue, kMaxArguments> integers;
};

FormatBuffer buffer;

template <typename Result>
LamaValue Format(std::span<LamaValue> arguments, std::string_view name, Result (*function)(char*, ...)) {
  if (arguments.size() > kMaxArguments) {
    throw Error("{}: expected at most {} arguments, got {}", name, kMaxArguments, arguments.size());
  }

  // Match lamavm's x86-64 calling convention. The runtime interprets the format.
  for (std::size_t i = 0; i < arguments.size(); ++i) {
    buffer.types[i] = &ffi_type_pointer;
    if (IsInteger(arguments[i])) {
      buffer.integers[i] = UNBOX(arguments[i]);
      buffer.addresses[i] = &buffer.integers[i];
    } else {
      buffer.addresses[i] = &arguments[i];
    }
  }

  constexpr bool returns_string = std::is_same_v<Result, void*>;
  auto* result_type = returns_string ? &ffi_type_pointer : &ffi_type_void;
  const auto count = static_cast<unsigned>(arguments.size());
  ffi_cif cif;
  if (ffi_prep_cif_var(&cif, FFI_DEFAULT_ABI, 1, count, result_type, buffer.types.data()) != FFI_OK) {
    throw Error("{}: cannot prepare variadic call", name);
  }

  void* result = nullptr;
  ffi_call(&cif, FFI_FN(function), returns_string ? &result : nullptr, buffer.addresses.data());
  return returns_string ? reinterpret_cast<LamaValue>(result) : BoxInteger(0);
}

}  // namespace

LamaValue Printf(std::span<LamaValue> arguments) { return Format(arguments, "printf", Bprintf); }

LamaValue Sprintf(std::span<LamaValue> arguments) { return Format(arguments, "sprintf", Bsprintf); }

LamaValue Failure(std::span<LamaValue> arguments) { return Format(arguments, "failure", failure); }

}  // namespace lama
