#include "lama/vm.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <span>

#include "lama/error.hpp"
#include "lama/instructions.hpp"
#include "lama/module.hpp"
#include "lama/opcode.hpp"

namespace lama {
namespace {

[[noreturn]] void InvalidOpcode(VM& vm) {
  // Dispatch has consumed exactly one opcode byte and no operands.
  const auto ip = vm.Reader().IP() - 1;
  const auto opcode = static_cast<Opcode>(vm.CurrentModule().Code()[ip]);
  if (opcode == Closure::Code) {
    throw Error("code+{}: {} is not implemented", ip, Closure::Mnemonic);
  }
  if (opcode == Opcode::END_OF_FILE) {
    throw Error("code+{}: unexpected EOF inside a function", ip);
  }
  throw Error("code+{}: unknown or unsupported opcode 0x{:02X}", ip, static_cast<unsigned>(opcode));
}

template <typename... Instructions>
consteval auto MakeDispatchTable(InstructionList<Instructions...>) {
  constexpr std::array codes{Instructions::Code...};
  static_assert(((std::ranges::count(codes, Instructions::Code) == 1) && ...), "duplicate opcode in instruction list");

  using Handler = void (*)(VM&);
  std::array<Handler, 256> handlers{};
  handlers.fill(InvalidOpcode);
  ((handlers[static_cast<std::uint8_t>(Instructions::Code)] = &Instructions::Execute), ...);
  return handlers;
}

constexpr auto kDispatchTable = MakeDispatchTable(ExecutableInstructions{});

}  // namespace

VM::VM(const Module& module, std::span<char*> arguments)
    : module_(&module),
      reader_(module.Code()),
      values_(module.GlobalCount()),
      globals_(values_.GlobalSlots()),
      operands_(values_.StackSlots()),
      runtime_(LiveRoots(), arguments) {}

void VM::Run() {
  RequireBegin(CurrentModule(), 0);
  try {
    while (!Finished()) {
      const auto opcode = reader_.Read<std::uint8_t>();
      kDispatchTable[opcode](*this);
    }
  } catch (Error& error) {
    error.SetLine(calls_.CurrentLine());
    throw;
  }
}

}  // namespace lama
