#pragma once

#include <cstddef>

#include "lama/bytecode_reader.hpp"
#include "lama/capture.hpp"
#include "lama/closure_entry.hpp"
#include "lama/closures.hpp"
#include "lama/error.hpp"
#include "lama/instruction_set.hpp"
#include "lama/lama_value.hpp"
#include "lama/module_table.hpp"
#include "lama/targets.hpp"
#include "lama/vm.hpp"

namespace lama {

inline void Execute(BeginClosure op, VM& vm) {
  const auto [arguments, locals, captures] = op.ReadOperands(vm.Reader());
  vm.Begin(arguments, locals);
}

inline LamaValue LoadCaptureSource(VM& vm, Capture source) {
  const auto index = static_cast<Uint32>(source.index);
  switch (source.kind) {
    case CaptureKind::Global:
      return vm.ResolveGlobal(Reference{source.index}, Closure::Mnemonic).Load();
    case CaptureKind::Local:
      return vm.Local(index);
    case CaptureKind::Argument:
      return vm.Argument(index);
    case CaptureKind::EnclosingCapture:
      return ReadCapture(vm.Closure(), index);
  }
  throw Error("CLOSURE: unsupported capture kind {}", static_cast<unsigned>(source.kind));
}

inline void Execute(Closure op, VM& vm) {
  const auto [target, count] = op.ReadOperands(vm.Reader());
  CheckClosureTarget(vm.CurrentModule(), target, count);

  static_assert(ModuleTable::kCapacity <= 256);
  vm.Push(ClosureEntry{vm.CurrentModuleIndex(), target.value}.Pack());
  ReadCaptures(vm.Reader(), count, [&](Capture source) { vm.Push(LoadCaptureSource(vm, source)); });
  vm.ApplyRuntime(static_cast<std::size_t>(count) + 1, MakeClosure);
}

inline void Execute(LoadCapture op, VM& vm) {
  const auto [index] = op.ReadOperands(vm.Reader());
  vm.Push(ReadCapture(vm.Closure(), index));
}

inline void Execute(StoreCapture op, VM& vm) {
  const auto [index] = op.ReadOperands(vm.Reader());
  const auto closure = vm.Closure();
  WriteCapture(closure, index, vm.RequireOperands(1).front());
}

}  // namespace lama
