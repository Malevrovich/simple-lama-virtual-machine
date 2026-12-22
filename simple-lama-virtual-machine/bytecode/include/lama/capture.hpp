#pragma once

#include <cstdint>

#include "lama/bytecode_reader.hpp"
#include "lama/error.hpp"

namespace lama {

enum class CaptureKind : std::uint8_t { Global = 0, Local = 1, Argument = 2, EnclosingCapture = 3 };

struct Capture {
  CaptureKind kind;
  Int32 index;
};

inline Capture ReadCaptureSource(BytecodeReader& reader) {
  const auto ip = reader.IP();
  const auto kind = static_cast<CaptureKind>(reader.Read<std::uint8_t>());
  switch (kind) {
    case CaptureKind::Global:
      // Only a global can name an external symbol using a negative index.
      return {kind, reader.Read<Int32>()};
    case CaptureKind::Local:
    case CaptureKind::Argument:
    case CaptureKind::EnclosingCapture:
      return {kind, static_cast<Int32>(reader.Read<Uint32>())};
  }
  throw Error("code+{}: CLOSURE: invalid capture kind {}", ip, static_cast<unsigned>(kind));
}

// visit(capture) receives each source in closure slot order.
template <typename Visitor>
void ReadCaptures(BytecodeReader& reader, Uint32 count, Visitor visit) {
  static_assert(requires { visit(Capture{}); }, "Expected visit(capture)");

  for (Uint32 i = 0; i < count; ++i) {
    visit(ReadCaptureSource(reader));
  }
}

}  // namespace lama
