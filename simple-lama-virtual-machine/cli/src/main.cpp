#include <cstddef>
#include <iostream>
#include <optional>
#include <span>
#include <string_view>

#include "lama/error.hpp"
#include "lama/program.hpp"
#include "lama/vm.hpp"

namespace {

struct CommandLine {
  std::span<const char* const> include_paths;
  std::span<char*> arguments;
};

std::optional<CommandLine> ParseCommandLine(std::span<char*> argv) {
  if (argv.empty()) {
    return std::nullopt;
  }
  const auto options = argv.subspan(1);
  auto arguments = options;
  std::size_t count = 0;
  while (!arguments.empty() && std::string_view(arguments.front()) == "-I") {
    if (arguments.size() < 2 || arguments[1][0] == '\0') {
      return std::nullopt;
    }
    // Reuse the consumed option slots, leaving the program's argv intact.
    options[count++] = arguments[1];
    arguments = arguments.subspan(2);
  }
  if (arguments.empty() || !std::string_view(arguments.front()).ends_with(".bc")) {
    return std::nullopt;
  }
  return CommandLine{options.first(count), arguments};
}

}  // namespace

int main(int argc, char* argv[]) {
  const auto command = ParseCommandLine(std::span(argv, argc));
  if (!command) {
    std::cerr << "Usage: simple-lama-virtual-machine [-I DIR]... <module.bc> [args...]\n";
    return 1;
  }

  const auto* main_path = command->arguments.front();
  try {
    static const lama::Program program(main_path, command->include_paths);
    static lama::VM vm(program, command->arguments);
    vm.Run();
    return 0;
  } catch (const lama::Error& error) {
    std::cerr << main_path << ": ";
    if (const auto* module = error.ModuleName()) {
      std::cerr << "in module " << module << ": ";
    }
    if (const auto line = error.Line()) {
      std::cerr << "line " << *line << ": ";
    }
    std::cerr << error.what() << '\n';
    return 1;
  }
}
