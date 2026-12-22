#pragma once

#include <cstddef>
#include <optional>
#include <variant>

#include "lama/bytecode_reader.hpp"
#include "lama/closures.hpp"
#include "lama/error.hpp"
#include "lama/instruction_set.hpp"
#include "lama/lama_value.hpp"
#include "lama/module_table.hpp"
#include "lama/opcode.hpp"
#include "lama/program.hpp"
#include "lama/runtime.hpp"
#include "lama/targets.hpp"
#include "lama/vm.hpp"

namespace lama {

inline void RequireCallEntry(const LoadedModule& caller, SymbolLocation target, std::optional<LamaValue> closure) {
  const auto& bytecode = target.module.bytecode;
  try {
    if (closure) {
      RequireClosureEntry(bytecode, target.position, CaptureCount(*closure), CallClosure::Mnemonic);
    } else {
      RequireBegin(bytecode, target.position);
    }
  } catch (const Error& error) {
    if (&caller == &target.module) {
      throw;
    }
    throw Error("{} (target module '{}')", error.what(), bytecode.Name());
  }
}

inline void Invoke(VM& vm, const LoadedModule& origin, Reference target, Uint32 arguments,
                   std::optional<LamaValue> closure = std::nullopt) {
  const auto command = closure ? CallClosure::Mnemonic : Call::Mnemonic;
  const auto code = vm.CurrentModule().Code();
  const auto resume = vm.Reader().IP();
  if (resume >= code.size() || code[resume] == static_cast<std::byte>(Opcode::END_OF_FILE)) {
    throw Error("{}: missing return instruction at code+{}", command, resume);
  }

  const auto function = vm.ResolveFunction(origin, target, arguments, command);
  if (const auto* adapter = std::get_if<Runtime::Adapter>(&function)) {
    return vm.CallRuntime(*adapter, arguments, closure.has_value());
  }

  const auto& location = std::get<SymbolLocation>(function);
  // Only internal closure entries have already been checked at creation.
  if (!closure || target.IsExternal()) {
    RequireCallEntry(vm.CurrentLoadedModule(), location, closure);
  }
  vm.Call(location, arguments, closure.has_value());
}

inline void Execute(Call op, VM& vm) {
  const auto [target, arguments] = op.ReadOperands(vm.Reader());
  Invoke(vm, vm.CurrentLoadedModule(), target, arguments);
}

inline void Execute(CallClosure op, VM& vm) {
  const auto [arguments] = op.ReadOperands(vm.Reader());
  const auto closure = vm.RequireOperands(static_cast<std::size_t>(arguments) + 1).front();
  const auto entry = ClosureTarget(closure);
  Invoke(vm, vm.LoadedModuleAt(entry.module_index), Reference{entry.reference}, arguments, closure);
}

}  // namespace lama
