#pragma once

#include <cstdint>

namespace lama {

enum class Opcode : std::uint8_t {
  CONST = 0x10,
  END = 0x16,
  BEGIN = 0x52,
  CLOSURE = 0x54,
  CALL = 0x56,
  LINE = 0x5B,
  END_OF_FILE = 0xFF,
};

}  // namespace lama
