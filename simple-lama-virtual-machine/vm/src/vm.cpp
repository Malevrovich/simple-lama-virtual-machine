#include "lama/vm.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <span>

#include "lama/error.hpp"
#include "lama/instructions.hpp"
#include "lama/module.hpp"
#include "lama/opcode.hpp"
#include "lama/program.hpp"

namespace lama {
namespace {

[[noreturn]] void InvalidOpcode(VM& vm) {
  // Dispatch has consumed exactly one opcode byte and no operands.
  const auto ip = vm.Reader().IP() - 1;
  const auto opcode = static_cast<Opcode>(vm.CurrentModule().Code()[ip]);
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

VM::VM(const Program& program, std::span<char*> arguments)
    : program_(program),
      module_(&program.InitializationOrder().front()),
      reader_(CurrentModule().Code()),
      values_(program.GlobalCount()),
      globals_(values_.GlobalSlots()),
      operands_(values_.StackSlots()),
      runtime_(LiveRoots(), arguments) {}

void VM::Run() {
  try {
    for (const auto& module : program_.InitializationOrder()) {
      RunModule(module);
    }
  } catch (Error& error) {
    if (module_ != &program_.InitializationOrder().back()) {
      error.SetModuleName(CurrentModule().Name());
    }
    error.SetLine(calls_.CurrentLine());
    throw;
  }
}

void VM::RunModule(const LoadedModule& module) {
  module_ = &module;
  reader_.Reset(CurrentModule().Code());
  RequireBegin(CurrentModule(), 0);
  calls_.StartRoot();

  while (!calls_.Empty()) {
    const auto opcode = reader_.Read<std::uint8_t>();
    kDispatchTable[opcode](*this);
  }
  Pop();
}

}  // namespace lama
