#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>
#include <utility>

#include "lama/bytecode_reader.hpp"
#include "lama/call_stack.hpp"
#include "lama/global_variables.hpp"
#include "lama/lama_value.hpp"
#include "lama/module.hpp"
#include "lama/operand_stack.hpp"
#include "lama/runtime.hpp"
#include "lama/value_storage.hpp"

namespace lama {

class VM {
 public:
  // Keep the VM in static storage and modules at stable addresses.
  VM(const Module& module, std::span<char*> arguments);
  VM(const Module&&, std::span<char*>) = delete;

  void Run();

  const Module& CurrentModule() const noexcept { return *module_; }
  BytecodeReader& Reader() noexcept { return reader_; }
  bool Finished() const noexcept { return calls_.Empty(); }
  std::span<LamaValue> LiveRoots() noexcept { return values_.LiveRoots(operands_.Size()); }

  void Push(LamaValue value) { operands_.Push(value); }
  LamaValue Pop() { return operands_.Pop(); }
  std::span<LamaValue> RequireOperands(std::size_t count) { return operands_.RequireOperands(count); }
  void Apply(std::size_t count, auto operation) { operands_.Apply(count, std::move(operation)); }

  LamaValue& Global(std::size_t index) { return globals_.At(index); }
  LamaValue& Argument(std::size_t index) { return operands_.Values()[calls_.ArgumentSlot(index)]; }
  LamaValue& Local(std::size_t index) { return operands_.Values()[calls_.LocalSlot(index)]; }
  LamaValue& Closure() { return operands_.Values()[calls_.ClosureSlot()]; }

  template <typename Instruction>
  auto ReadOperands();

  void Call(const Module& module, std::size_t ip, std::uint32_t arguments, bool has_closure = false);
  void Call(const Module&&, std::size_t, std::uint32_t, bool = false) = delete;
  void CallExternal(std::string_view name, std::uint32_t arguments);
  void Begin(std::uint32_t arguments, std::uint32_t locals) { calls_.Begin(operands_, arguments, locals); }
  void SetLine(std::uint32_t line) { calls_.SetLine(line); }
  void Return();

 private:
  const Module* module_;
  BytecodeReader reader_;
  ValueStorage values_;
  GlobalVariables globals_;
  OperandStack operands_;
  CallStack calls_;
  Runtime runtime_;
};

template <typename Instruction>
auto VM::ReadOperands() {
  return reader_.Read<typename Instruction::Operands>();
}

inline void VM::Call(const Module& module, std::size_t ip, std::uint32_t arguments, bool has_closure) {
  const BytecodeReader target(module.Code(), ip);
  calls_.Call(operands_, {module_, reader_.IP()}, arguments, has_closure);
  reader_ = target;
  module_ = &module;
}

inline void VM::CallExternal(std::string_view name, std::uint32_t arguments) {
  Apply(arguments, [this, name](std::span<LamaValue> inputs) { return runtime_.Call(name, inputs, LiveRoots()); });
}

inline void VM::Return() {
  const auto resume = calls_.End(operands_);
  if (resume.module != nullptr) {
    reader_.Reset(resume.module->Code(), resume.ip);
    module_ = resume.module;
  }
}

}  // namespace lama
