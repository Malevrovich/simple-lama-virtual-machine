#pragma once

#include <array>
#include <cstddef>
#include <optional>
#include <span>
#include <string_view>

#include "lama/module.hpp"

namespace lama {

struct LoadedModule {
  Module bytecode;
  std::size_t globals_base = 0;
};

class ModuleTable {
 public:
  static constexpr std::size_t kCapacity = 256;

  ModuleTable() = default;
  ModuleTable(const ModuleTable&) = delete;
  ModuleTable& operator=(const ModuleTable&) = delete;

  std::span<const LoadedModule> Ready() const noexcept { return std::span(slots_).first(ready_); }
  std::size_t GlobalCount() const noexcept { return globals_; }

  const LoadedModule* FindReady(std::string_view name) const noexcept { return Find(Ready(), name); }
  bool IsPending(std::string_view name) const noexcept;
  bool Full() const noexcept { return ready_ == top_; }

  std::size_t Depth() const noexcept { return kCapacity - top_; }
  const Module& Current() const noexcept { return slots_[top_].bytecode; }
  void Push(Module&& module) noexcept;
  std::optional<std::string_view> NextImport() noexcept;
  void Finish() noexcept;

 private:
  static const LoadedModule* Find(std::span<const LoadedModule> modules, std::string_view name) noexcept;

  // Only ready modules have a globals base. Pending modules reuse it as their import cursor.
  std::size_t& ImportCursor() noexcept { return slots_[top_].globals_base; }

  // [ready in initialization order | free | pending with the top on the left]
  std::array<LoadedModule, kCapacity> slots_;
  std::size_t ready_ = 0;
  std::size_t top_ = kCapacity;
  std::size_t globals_ = 0;
};

inline const LoadedModule* ModuleTable::Find(std::span<const LoadedModule> modules, std::string_view name) noexcept {
  for (const auto& module : modules) {
    if (module.bytecode.Name() == name) {
      return &module;
    }
  }
  return nullptr;
}

}  // namespace lama
