#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>

#include "lama/error.hpp"
#include "lama/operand_stack.hpp"

namespace lama {

struct LoadedModule;

struct ReturnAddress {
  const LoadedModule* module;
  std::size_t ip;
};

class CallStack {
 public:
  static constexpr std::size_t kCapacity = 1 << 16;

  CallStack() = default;
  CallStack(const CallStack&) = delete;
  CallStack& operator=(const CallStack&) = delete;

  bool Empty() const noexcept { return depth_ == 0; }
  std::optional<std::uint32_t> CurrentLine() const noexcept;
  void SetLine(std::uint32_t line) { frames_[CurrentIndex()].line = static_cast<std::int32_t>(line); }

  std::size_t ArgumentSlot(std::size_t index) const;
  std::size_t LocalSlot(std::size_t index) const;
  std::size_t ClosureSlot() const;

  void StartRoot();
  void Call(OperandStack& operands, ReturnAddress resume, std::uint32_t arguments, bool has_closure);
  void Begin(OperandStack& operands, std::uint32_t arguments, std::uint32_t locals);
  ReturnAddress End(OperandStack& operands);

 private:
  static constexpr std::int32_t kNoLine = -1;

  // Keep Frame trivially default-constructible so only live frames are initialized.
  struct Frame {
    ReturnAddress resume;
    std::size_t bp;
    std::uint32_t arguments;
    std::uint32_t locals;
    std::int32_t line;
    bool has_closure;
    bool begun;

    std::size_t FirstArgument() const noexcept { return bp + has_closure; }
    std::size_t FirstLocal() const noexcept { return FirstArgument() + arguments; }
    std::size_t FirstOperand() const noexcept { return FirstLocal() + locals; }
  };

  std::size_t CurrentIndex() const;
  const Frame& Active() const;

  std::array<Frame, kCapacity> frames_;
  std::size_t depth_ = 0;
};

inline std::size_t CallStack::CurrentIndex() const {
  if (Empty()) {
    throw Error("no current call frame");
  }
  return depth_ - 1;
}

inline std::optional<std::uint32_t> CallStack::CurrentLine() const noexcept {
  const auto line = Empty() ? kNoLine : frames_[depth_ - 1].line;
  if (line < 0) {
    return std::nullopt;
  }
  return static_cast<std::uint32_t>(line);
}

inline const CallStack::Frame& CallStack::Active() const {
  const auto& frame = frames_[CurrentIndex()];
  if (!frame.begun) {
    throw Error("expected BEGIN at function entry");
  }
  return frame;
}

inline std::size_t CallStack::ArgumentSlot(std::size_t index) const {
  const auto& frame = Active();
  if (index >= frame.arguments) {
    throw Error("argument index {} out of range ({} arguments)", index, frame.arguments);
  }
  return frame.FirstArgument() + index;
}

inline std::size_t CallStack::LocalSlot(std::size_t index) const {
  const auto& frame = Active();
  if (index >= frame.locals) {
    throw Error("local index {} out of range ({} locals)", index, frame.locals);
  }
  return frame.FirstLocal() + index;
}

inline std::size_t CallStack::ClosureSlot() const {
  const auto& frame = Active();
  if (!frame.has_closure) {
    throw Error("current call has no closure");
  }
  return frame.bp;
}

inline void CallStack::Call(OperandStack& operands, ReturnAddress resume, std::uint32_t arguments, bool has_closure) {
  Active();
  if (depth_ == kCapacity) {
    throw Error("call stack overflow (limit {} frames)", kCapacity);
  }

  // CALLC consumes the closure immediately below its arguments.
  const auto bp = operands.TakeInputs(static_cast<std::size_t>(arguments) + has_closure);
  frames_[depth_++] = {.resume = resume,
                       .bp = bp,
                       .arguments = arguments,
                       .locals = 0,
                       .line = kNoLine,
                       .has_closure = has_closure,
                       .begun = false};
}

inline ReturnAddress CallStack::End(OperandStack& operands) {
  const auto& frame = Active();
  const auto caller_base = depth_ == 1 ? frame.bp : frames_[depth_ - 2].FirstOperand();
  operands.Restore(frame.bp, caller_base);
  --depth_;
  return frame.resume;
}

}  // namespace lama
