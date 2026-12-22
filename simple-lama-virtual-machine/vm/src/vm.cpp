#include "lama/vm.hpp"

#include <cstdint>
#include <span>

#include "lama/error.hpp"
#include "lama/instruction_set.hpp"
#include "lama/instructions.hpp"
#include "lama/module.hpp"
#include "lama/opcode.hpp"
#include "lama/program.hpp"
#include "lama/targets.hpp"

namespace lama {
namespace {

[[noreturn]] void InvalidOpcode(VM& vm) {
  // Dispatch has consumed exactly one opcode byte and no operands.
  const auto ip = vm.Reader().IP() - 1;
  ThrowInvalidOpcode(ip, static_cast<Opcode>(vm.CurrentModule().Code()[ip]));
}

constexpr auto kDispatchTable = Instructions::MakeTable(
    InvalidOpcode, []<typename Command>(Command) { return [](VM& vm) { Execute(Command{}, vm); }; });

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
