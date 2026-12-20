#pragma once

#include <cstddef>
#include <span>
#include <string_view>

#include "lama/lama_value.hpp"

extern "C" {
extern std::size_t __gc_stack_top, __gc_stack_bottom;
}

namespace lama {

// Lama's heap and GC bounds are process-wide. Only one Runtime may be alive.
// Each root span, even an empty one, must have a reserved word immediately before it.
class Runtime {
 public:
  using Adapter = LamaValue (*)(std::span<LamaValue>);
  using GlobalAddress = void**;

  Runtime(std::span<LamaValue> roots, std::span<char*> arguments);
  ~Runtime();
  Runtime(const Runtime&) = delete;
  Runtime& operator=(const Runtime&) = delete;

  Adapter TryResolveFunction(std::string_view name, std::size_t arity, std::string_view caller) const;
  GlobalAddress TryResolveGlobal(std::string_view name) const noexcept;
  void PublishRoots(std::span<LamaValue> roots) noexcept;
};

inline void Runtime::PublishRoots(std::span<LamaValue> roots) noexcept {
  static_assert(sizeof(LamaValue) == sizeof(std::size_t));
  __gc_stack_top = reinterpret_cast<std::size_t>(roots.data() - 1);
  __gc_stack_bottom = reinterpret_cast<std::size_t>(roots.data() + roots.size());
}

}  // namespace lama
