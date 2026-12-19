#include <cstring>
#include <iostream>
#include <variant>

#include "lama/module.hpp"

namespace {

void ReportError(const char* path, const lama::LoadError& error) noexcept {
  std::cerr << path;
  if (error.offset) {
    std::cerr << ": byte " << *error.offset;
  }
  std::cerr << ": " << error.message;
  if (error.system_error != 0) {
    std::cerr << ": " << std::strerror(error.system_error);
  }
  std::cerr << '\n';
}

}  // namespace

int main(int argc, char* argv[]) {
  if (argc != 2) {
    std::cerr << "Usage: simple-lama-virtual-machine <module.bc>\n";
    return 1;
  }

  auto result = lama::Module::Load(argv[1]);
  if (const auto* error = std::get_if<lama::LoadError>(&result)) {
    ReportError(argv[1], *error);
    return 1;
  }
  return 0;
}
