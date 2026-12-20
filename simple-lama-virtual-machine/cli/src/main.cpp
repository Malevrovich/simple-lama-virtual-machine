#include <iostream>
#include <span>

#include "lama/error.hpp"
#include "lama/module.hpp"
#include "lama/vm.hpp"

int main(int argc, char* argv[]) {
  if (argc != 2) {
    std::cerr << "Usage: simple-lama-virtual-machine <module.bc>\n";
    return 1;
  }

  try {
    static const auto module = lama::Module::Load(argv[1]);
    static lama::VM vm(module, std::span(argv, argc).subspan(1));
    vm.Run();
    return 0;
  } catch (const lama::Error& error) {
    std::cerr << argv[1] << ": ";
    if (const auto line = error.Line()) {
      std::cerr << "line " << *line << ": ";
    }
    std::cerr << error.what() << '\n';
    return 1;
  }
}
