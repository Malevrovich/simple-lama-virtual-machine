#include "lama/program.hpp"

#include <array>
#include <format>
#include <iterator>
#include <limits.h>
#include <optional>
#include <span>
#include <string_view>
#include <utility>

#include "lama/error.hpp"
#include "lama/module.hpp"
#include "lama/module_table.hpp"

namespace lama {
namespace {

std::string_view Directory(std::string_view path) {
  const auto slash = path.rfind('/');
  return slash == std::string_view::npos ? "." : path.substr(0, slash + 1);
}

std::optional<Module> TryImport(std::string_view directory, std::string_view name) {
  std::array<char, PATH_MAX> path;
  const auto* separator = directory.ends_with('/') ? "" : "/";
  const auto [end, size] = std::format_to_n(path.begin(), path.size() - 1, "{}{}{}.bc", directory, separator, name);
  if (size >= std::ssize(path)) {
    throw Error("module path too long for '{}.bc' in '{}'", name, directory);
  }
  *end = '\0';

  try {
    return Module::TryLoad(path.data());
  } catch (const Error& error) {
    Error failure("{} (directory '{}')", error.what(), directory);
    failure.SetModuleName(name);
    throw failure;
  }
}

Module LoadImport(std::string_view name, std::string_view directory, std::span<const char* const> include_paths) {
  if (name.empty() || name == "." || name == ".." || name.find('/') != std::string_view::npos) {
    throw Error("invalid import name '{}'", name);
  }
  if (auto module = TryImport(directory, name)) {
    return std::move(*module);
  }
  for (const auto* path : include_paths) {
    if (auto module = TryImport(path, name)) {
      return std::move(*module);
    }
  }
  throw Error("imported module not found: '{}.bc'", name);
}

}  // namespace

Program::Program(const char* main_path, std::span<const char* const> include_paths) {
  const auto directory = Directory(main_path);
  modules_.Push(Module::Load(main_path));
  while (modules_.Depth() != 0) {
    const auto name = modules_.NextImport();
    if (!name) {
      modules_.Finish();
      continue;
    }

    if (*name == kStd || modules_.FindReady(*name)) {
      continue;
    }

    const auto* importer = modules_.Current().Name();
    if (modules_.IsPending(*name)) {
      throw Error("circular import: {} -> {}", importer, *name);
    }
    if (modules_.Full()) {
      throw Error("module limit exceeded ({}): {} imports '{}'", ModuleTable::kCapacity, importer, *name);
    }

    try {
      modules_.Push(LoadImport(*name, directory, include_paths));
    } catch (Error& error) {
      if (modules_.Depth() > 1 && !error.ModuleName()) {
        error.SetModuleName(importer);
      }
      throw;
    }
  }
}

}  // namespace lama
