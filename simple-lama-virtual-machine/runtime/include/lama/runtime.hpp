#pragma once

#include <span>
#include <string_view>

#include "lama/lama_value.hpp"

namespace lama {

// Lama's heap and GC bounds are process-wide. Only one Runtime may be alive.
// Each root span, even an empty one, must have a reserved word immediately before it.
class Runtime {
 public:
  Runtime(std::span<LamaValue> roots, std::span<char*> arguments);
  ~Runtime();
  Runtime(const Runtime&) = delete;
  Runtime& operator=(const Runtime&) = delete;

  LamaValue Call(std::string_view name, std::span<LamaValue> arguments, std::span<LamaValue> roots);

 private:
  void PublishRoots(std::span<LamaValue> roots) noexcept;
};

}  // namespace lama
