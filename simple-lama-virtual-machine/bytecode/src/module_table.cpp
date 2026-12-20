#include "lama/module_table.hpp"

#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <span>
#include <string_view>
#include <utility>

#include "lama/module.hpp"

namespace lama {

bool ModuleTable::IsPending(std::string_view name) const noexcept {
  return Find(std::span(slots_).subspan(top_), name) != nullptr;
}

void ModuleTable::Push(Module&& module) noexcept {
  slots_[--top_].bytecode = std::move(module);
  ImportCursor() = 0;
}

std::optional<std::string_view> ModuleTable::NextImport() noexcept { return Current().ImportAt(ImportCursor()++); }

void ModuleTable::Finish() noexcept {
  static_assert(kCapacity <= std::numeric_limits<std::size_t>::max() / std::numeric_limits<std::int32_t>::max());

  auto& ready = slots_[ready_];
  if (!Full()) {
    ready.bytecode = std::move(slots_[top_].bytecode);
  }
  ready.globals_base = globals_;
  globals_ += ready.bytecode.GlobalCount();
  ++ready_;
  ++top_;
}

}  // namespace lama
