#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>
#include <utility>

#include "lama/bytecode_reader.hpp"
#include "lama/call_stack.hpp"
#include "lama/error.hpp"
#include "lama/global_variables.hpp"
#include "lama/lama_value.hpp"
#include "lama/module.hpp"
#include "lama/operand_stack.hpp"
#include "lama/program.hpp"
#include "lama/runtime.hpp"
#include "lama/value_storage.hpp"

namespace lama {

class VM {
 public:
  // Keep both in static storage. The program must outlive the VM.
  VM(const Program& program, std::span<char*> arguments);
  VM(const Program&&, std::span<char*>) = delete;

  // Run once per VM.
  void Run();

  const Module& CurrentModule() const noexcept { return module_->bytecode; }
  BytecodeReader& Reader() noexcept { return reader_; }
  std::span<LamaValue> LiveRoots() noexcept { return values_.LiveRoots(operands_.Size()); }

  void Push(LamaValue value) { operands_.Push(value); }
  LamaValue Pop() { return operands_.Pop(); }
  std::span<LamaValue> RequireOperands(std::size_t count) { return operands_.RequireOperands(count); }
  void Apply(std::size_t count, auto operation) { operands_.Apply(count, std::move(operation)); }
  void ApplyRuntime(std::size_t count, auto operation);

  LamaValue& Global(std::size_t index) { return globals_.At(*module_, index); }
  LamaValue& Argument(std::size_t index) { return operands_.Values()[calls_.ArgumentSlot(index)]; }
  LamaValue& Local(std::size_t index) { return operands_.Values()[calls_.LocalSlot(index)]; }
  LamaValue Closure() { return operands_.Values()[calls_.ClosureSlot()]; }

  template <typename Instruction>
  auto ReadOperands();

  std::string_view RequireString(std::size_t offset, std::string_view description) const;

  void Call(std::size_t ip, std::uint32_t arguments, bool has_closure);
  void CallExternal(std::string_view name, std::uint32_t arguments, bool has_closure);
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

inline std::string_view VM::RequireString(std::size_t offset, std::string_view description) const {
  const auto text = CurrentModule().StringAt(offset);
  if (!text) {
    throw Error("{} offset {} outside string table", description, offset);
  }
  return *text;
}

inline void VM::Call(std::size_t ip, std::uint32_t arguments, bool has_closure) {
  const BytecodeReader target(CurrentModule().Code(), ip);
  calls_.Call(operands_, {module_, reader_.IP()}, arguments, has_closure);
  reader_ = target;
}

inline void VM::CallExternal(std::string_view name, std::uint32_t arguments, bool has_closure) {
  const auto adapter = runtime_.Resolve(name, arguments, has_closure ? "CALLC" : "CALL");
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
