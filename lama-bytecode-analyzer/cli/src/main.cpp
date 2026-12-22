#include <cstddef>
#include <exception>
#include <ios>
#include <iostream>
#include <new>
#include <span>

#include "analyzer/analysis.hpp"
#include "lama/bytecode.hpp"

namespace {

void PrintFrequency(std::span<const std::byte> bytes, std::size_t count) {
  std::cout << count << '\t';
  lama::PrintSequence(std::cout, bytes);
  std::cout << '\n';
}

}  // namespace

int main(int argc, char* argv[]) {
  if (argc != 2) {
    std::cerr << "Usage: lama-bytecode-analyzer <module.bc>\n";
    return 1;
  }

  try {
    const lama::Bytecode code(argv[1]);
    std::cout.exceptions(std::ios::failbit | std::ios::badbit);
    analyzer::Analyze(code, PrintFrequency);
    std::cout.flush();
    return 0;
  } catch (const std::ios::failure&) {
    std::cout.exceptions(std::ios::goodbit);
    std::cerr << "Failed to write frequencies\n";
  } catch (const std::bad_alloc&) {
    std::cerr << argv[1] << ": insufficient memory for bytecode analysis\n";
  } catch (const std::exception& error) {
    std::cerr << argv[1] << ": " << error.what() << '\n';
  }
  return 1;
}
