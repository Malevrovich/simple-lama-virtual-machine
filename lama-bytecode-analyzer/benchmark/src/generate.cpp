#include <algorithm>
#include <cerrno>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "lama/opcode.hpp"

namespace {

using lama::Opcode;

constexpr char kName[] = "Sample";
// Header, string table, BEGIN, CONST, END, EOF.
constexpr auto kFixedBytes = 24 + sizeof(kName) + 9 + 5 + 1 + 1;
constexpr auto kBodyBytes = (2ULL << 30) - kFixedBytes;
constexpr int kTagBytes = 9;
static_assert(kBodyBytes % kTagBytes == 0);
constexpr int kTags = kBodyBytes / kTagBytes;
constexpr int kSequences = 2 * (kTags + 3) - 1;

int Period(double percent) {
  // Each TAG after the first cycle repeats a single and a pair, except the first wraparound pair.
  const int repeats = static_cast<int>(std::round(kSequences * percent / 100));
  return std::max(1, kTags - (repeats + 1) / 2);
}

void WriteProgram(std::FILE* file, int period) {
  const auto opcode = [&](Opcode op) { std::fputc(static_cast<int>(op), file); };
  const auto integer = [&](std::uint32_t value) {
    const unsigned char bytes[] = {static_cast<unsigned char>(value), static_cast<unsigned char>(value >> 8),
                                   static_cast<unsigned char>(value >> 16), static_cast<unsigned char>(value >> 24)};
    std::fwrite(bytes, 1, sizeof(bytes), file);
  };

  std::fwrite("LaMa", 1, 4, file);
  integer(1);
  integer(sizeof(kName));
  integer(0);
  integer(0);
  integer(0);
  std::fwrite(kName, 1, sizeof(kName), file);

  opcode(Opcode::BEGIN);
  integer(0);
  integer(0);
  opcode(Opcode::CONST);
  integer(0);
  for (int i = 0; i < kTags; ++i) {
    if (std::ferror(file)) {
      return;
    }
    opcode(Opcode::TAG);
    integer(0);
    integer(i % period);
  }
  opcode(Opcode::END);
  opcode(Opcode::END_OF_FILE);
}

bool Generate(const char* path, int period) {
  auto* file = std::fopen(path, "wbx");
  if (!file) {
    std::perror(path);
    return false;
  }

  WriteProgram(file, period);
  const bool write_failed = std::ferror(file);
  const int write_error = errno;
  if (std::fclose(file) == 0 && !write_failed) {
    return true;
  }

  std::fprintf(stderr, "Failed to write %s: %s\n", path, std::strerror(write_failed ? write_error : errno));
  if (std::remove(path) != 0) {
    std::perror("Cannot remove incomplete bytecode");
  }
  return false;
}

}  // namespace

int main(int argc, char* argv[]) {
  if (argc != 3) {
    std::fprintf(stderr, "Usage: generate-benchmark-bytecode <repeat-percent> <output.bc>\n");
    return 1;
  }

  char* end = nullptr;
  errno = 0;
  const double percent = std::strtod(argv[1], &end);
  if (errno == ERANGE || end == argv[1] || *end != '\0' || !(percent >= 0 && percent <= 100)) {
    std::fprintf(stderr, "Expected a repeat percentage between 0 and 100\n");
    return 1;
  }

  const int period = Period(percent);
  if (!Generate(argv[2], period)) {
    return 1;
  }

  const int repeats = std::max(0, 2 * (kTags - period) - 1);
  std::printf("TAG period %d, %d unique out of %d sequences, %.9f%% repeats\n", period, kSequences - repeats,
              kSequences, 100.0 * repeats / kSequences);
}
