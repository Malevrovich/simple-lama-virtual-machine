#pragma once

#include <cstddef>
#include <optional>
#include <span>
#include <string_view>
#include <variant>

#include "lama/error.hpp"
#include "lama/module.hpp"
#include "lama/module_table.hpp"

namespace lama {

struct SymbolLocation {
  const LoadedModule& module;
  std::size_t position;
};

class Program {
 public:
  Program(const char* main_path, std::span<const char* const> include_paths);
  Program(const Program&) = delete;
  Program& operator=(const Program&) = delete;

  std::span<const LoadedModule> InitializationOrder() const noexcept { return modules_.Ready(); }
  std::size_t GlobalCount() const noexcept { return modules_.GlobalCount(); }
  auto ResolveImport(const Module& origin, std::string_view name, PublicSymbol::Kind kind, std::string_view caller,
                     auto lookup_std) const;

 private:
  static constexpr std::string_view kStd = "Std";

  std::optional<SymbolLocation> FindPublic(std::string_view module_name, std::string_view name,
                                           PublicSymbol::Kind kind) const noexcept;

  ModuleTable modules_;
};

inline std::optional<SymbolLocation> Program::FindPublic(std::string_view module_name, std::string_view name,
                                                         PublicSymbol::Kind kind) const noexcept {
  const auto* module = modules_.FindReady(module_name);
  if (!module) {
    return std::nullopt;
  }
  for (std::size_t i = 0; const auto symbol = module->bytecode.PublicSymbolAt(i); ++i) {
    if (symbol->kind == kind && symbol->name == name) {
      return SymbolLocation{*module, symbol->position};
    }
  }
  return std::nullopt;
}

inline auto Program::ResolveImport(const Module& origin, std::string_view name, PublicSymbol::Kind kind,
                                   std::string_view caller, auto lookup_std) const {
  using Result = std::variant<SymbolLocation, decltype(lookup_std())>;
  // Later imports shadow earlier ones, including Std.
  for (auto i = origin.ImportCount(); i > 0; --i) {
    const auto imported = *origin.ImportAt(i - 1);
    if (imported == kStd) {
      if (const auto native = lookup_std()) {
        return Result{native};
      }
    } else if (const auto symbol = FindPublic(imported, name, kind)) {
      return Result{*symbol};
    }
  }
  const auto description = kind == PublicSymbol::Kind::Function ? "function" : "global";
  throw Error("{}: unknown external {} '{}'", caller, description, name);
}

}  // namespace lama
