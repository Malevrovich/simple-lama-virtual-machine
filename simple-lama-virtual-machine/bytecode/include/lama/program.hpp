#pragma once

#include <cstddef>
#include <span>

#include "lama/module_table.hpp"

namespace lama {

class Program {
 public:
  Program(const char* main_path, std::span<const char* const> include_paths);
  Program(const Program&) = delete;
  Program& operator=(const Program&) = delete;

  std::span<const LoadedModule> InitializationOrder() const noexcept { return modules_.Ready(); }
  std::size_t GlobalCount() const noexcept { return modules_.GlobalCount(); }

 private:
  ModuleTable modules_;
};

}  // namespace lama
