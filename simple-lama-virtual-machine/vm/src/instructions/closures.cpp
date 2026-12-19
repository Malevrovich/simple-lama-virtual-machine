#include "lama/instructions/closures.hpp"

#include <cstdint>

#include "lama/bytecode_reader.hpp"
#include "lama/error.hpp"
#include "lama/vm.hpp"

namespace lama {

template <>
void Closure::Execute(VM& vm) {
  auto& reader = vm.Reader();
  reader.Read<Reference>();
  const auto count = reader.Read<Uint32>();

  for (Uint32 i = 0; i < count; ++i) {
    const auto ip = reader.IP();
    const auto kind = reader.Read<std::uint8_t>();
    if (kind == 0) {
      // Global captures can refer to an external name.
      reader.Read<Reference>();
    } else if (kind <= 3) {
      reader.Read<Uint32>();
    } else {
      throw Error("code+{}: {}: invalid capture kind {}", ip, Mnemonic, kind);
    }
  }
}

}  // namespace lama
