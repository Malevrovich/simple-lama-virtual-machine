#pragma once

#include <cstddef>
#include <iosfwd>
#include <optional>
#include <span>

#include "lama/error.hpp"
#include "lama/module.hpp"
#include "lama/opcode.hpp"
#include "lama/targets.hpp"

namespace lama {

enum class Continuation { None, Fallthrough, ReturnAddress };

struct Instruction {
  std::size_t end;
  std::optional<std::size_t> target;
  Continuation continuation;
};

class Bytecode {
 public:
  explicit Bytecode(const char* path) : module_(Module::Load(path)) {}

  std::span<const std::byte> Bytes() const noexcept { return module_.CodeWithoutEof(); }

  // visit(offset) receives byte offsets in the code section for the module entry and each exported function.
  template <typename Visitor>
  void ForEachEntry(Visitor visit) const;

  Instruction Read(std::size_t offset) const;

 private:
  Module module_;
};

void PrintSequence(std::ostream& out, std::span<const std::byte> bytes);

template <typename Visitor>
void Bytecode::ForEachEntry(Visitor visit) const {
  static_assert(requires(const std::size_t offset) { visit(offset); }, "Expected visit(code_offset)");

  // lamac -b omits the main entry from the public symbol table.
  constexpr std::size_t kModuleEntry = 0;
  RequireBegin(module_, kModuleEntry);
  visit(kModuleEntry);
  module_.ForEachPublicFunction([&](const std::size_t offset) {
    if (!IsFunctionEntry(static_cast<Opcode>(module_.Code()[offset]))) {
      throw Error("code+{}: public function must start with BEGIN or BEGIN_CLOSURE", offset);
    }
    visit(offset);
  });
}

}  // namespace lama
