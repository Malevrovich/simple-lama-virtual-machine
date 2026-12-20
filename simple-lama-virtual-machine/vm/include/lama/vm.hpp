#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>
#include <utility>
#include <variant>

#include "lama/bytecode_reader.hpp"
#include "lama/call_stack.hpp"
#include "lama/error.hpp"
#include "lama/global_variables.hpp"
#include "lama/lama_value.hpp"
#include "lama/module.hpp"
#include "lama/module_table.hpp"
#include "lama/operand_stack.hpp"
#include "lama/program.hpp"
#include "lama/runtime.hpp"
#include "lama/value_storage.hpp"

namespace lama {

class VM {
 public:
  using Function = std::variant<SymbolLocation, Runtime::Adapter>;

  // Keep both in static storage. The program must outlive the VM.
  VM(const Program& program, std::span<char*> arguments);
  VM(const Program&&, std::span<char*>) = delete;

  // Run once per VM.
  void Run();

  const Module& CurrentModule() const noexcept { return module_->bytecode; }
  const LoadedModule& CurrentLoadedModule() const noexcept { return *module_; }
  std::size_t CurrentModuleIndex() const noexcept;
  const LoadedModule& LoadedModuleAt(std::size_t index) const;
  BytecodeReader& Reader() noexcept { return reader_; }
  std::span<LamaValue> LiveRoots() noexcept { return values_.LiveRoots(operands_.Size()); }

  void Push(LamaValue value) { operands_.Push(value); }
  LamaValue Pop() { return operands_.Pop(); }
  std::span<LamaValue> RequireOperands(std::size_t count) { return operands_.RequireOperands(count); }
  void Apply(std::size_t count, auto operation) { operands_.Apply(count, std::move(operation)); }
  void ApplyRuntime(std::size_t count, auto operation);

  GlobalSlot ResolveGlobal(Reference reference, std::string_view caller);
  LamaValue& Argument(std::size_t index) { return operands_.Values()[calls_.ArgumentSlot(index)]; }
  LamaValue& Local(std::size_t index) { return operands_.Values()[calls_.LocalSlot(index)]; }
  LamaValue Closure() { return operands_.Values()[calls_.ClosureSlot()]; }

  template <typename Instruction>
  auto ReadOperands();

  Function ResolveFunction(const LoadedModule& origin, Reference target, std::uint32_t arguments,
                           std::string_view caller) const;
  void Call(SymbolLocation function, std::uint32_t arguments, bool has_closure);
  void CallRuntime(Runtime::Adapter adapter, std::uint32_t arguments, bool has_closure);
  void Begin(std::uint32_t arguments, std::uint32_t locals) { calls_.Begin(operands_, arguments, locals); }
  void SetLine(std::uint32_t line) { calls_.SetLine(line); }
  void Return();

 private:
  void RunModule(const LoadedModule& module);

  const Program& program_;
  const LoadedModule* module_;
  BytecodeReader reader_;
  ValueStorage values_;
  GlobalVariables globals_;
  OperandStack operands_;
  CallStack calls_;
  Runtime runtime_;
};

inline void VM::ApplyRuntime(std::size_t count, auto operation) {
  Apply(count, [this, &operation](std::span<LamaValue> inputs) {
    runtime_.PublishRoots(LiveRoots());
    return operation(inputs);
  });
}

template <typename Instruction>
auto VM::ReadOperands() {
  return reader_.Read<typename Instruction::Operands>();
}

inline std::size_t VM::CurrentModuleIndex() const noexcept {
  return static_cast<std::size_t>(module_ - program_.InitializationOrder().data());
}

inline const LoadedModule& VM::LoadedModuleAt(std::size_t index) const {
  const auto modules = program_.InitializationOrder();
  if (index >= modules.size()) {
    throw Error("CALLC: invalid closure module index {}", index);
  }
  return modules[index];
}

inline GlobalSlot VM::ResolveGlobal(Reference reference, std::string_view caller) {
  if (!reference.IsExternal()) {
    return globals_.At(*module_, reference.Offset());
  }

  const auto name = CurrentModule().RequireString(reference.Offset(), "global name", caller);
  const auto target = program_.ResolveImport(CurrentModule(), name, PublicSymbol::Kind::Global, caller,
                                             [&] { return runtime_.TryResolveGlobal(name); });
  if (const auto* symbol = std::get_if<SymbolLocation>(&target)) {
    return globals_.At(symbol->module, symbol->position);
  }
  return GlobalSlot{*std::get<Runtime::GlobalAddress>(target)};
}

inline VM::Function VM::ResolveFunction(const LoadedModule& origin, Reference target, std::uint32_t arguments,
                                        std::string_view caller) const {
  if (!target.IsExternal()) {
    return SymbolLocation{origin, target.Offset()};
  }

  const auto name = origin.bytecode.RequireString(target.Offset(), "function name", caller);
  return program_.ResolveImport(origin.bytecode, name, PublicSymbol::Kind::Function, caller,
                                [&] { return runtime_.TryResolveFunction(name, arguments, caller); });
}

inline void VM::Call(SymbolLocation function, std::uint32_t arguments, bool has_closure) {
  const BytecodeReader target(function.module.bytecode.Code(), function.position);
  calls_.Call(operands_, {module_, reader_.IP()}, arguments, has_closure);
  reader_ = target;
  module_ = &function.module;
}

inline void VM::CallRuntime(Runtime::Adapter adapter, std::uint32_t arguments, bool has_closure) {
  ApplyRuntime(static_cast<std::size_t>(arguments) + has_closure,
               [=](std::span<LamaValue> inputs) { return adapter(inputs.subspan(has_closure)); });
}

inline void VM::Return() {
  const auto resume = calls_.End(operands_);
  if (resume.module != nullptr) {
    reader_.Reset(resume.module->bytecode.Code(), resume.ip);
    module_ = resume.module;
  }
}

}  // namespace lama
