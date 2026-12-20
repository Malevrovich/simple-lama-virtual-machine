#include "lama/call_stack.hpp"

#include <cstddef>
#include <cstdint>

#include "lama/error.hpp"
#include "lama/operand_stack.hpp"

namespace lama {

void CallStack::StartRoot() {
  if (!Empty()) {
    throw Error("cannot start a module with active call frames");
  }
  frames_[0] = {.line = kNoLine};
  depth_ = 1;
}

void CallStack::Begin(OperandStack& operands, std::uint32_t arguments, std::uint32_t locals) {
  auto& frame = frames_[CurrentIndex()];
  if (frame.begun) {
    throw Error("unexpected BEGIN inside a function");
  }

  std::size_t slots = locals;
  if (depth_ == 1) {
    if (arguments != 0 && arguments != 2) {
      throw Error("module entry expects 0 or 2 arguments, got {}", arguments);
    }

    // lamac emits two main slots. Actual program arguments are in sysargs.
    frame.bp = operands.Size();
    slots += arguments;
  } else if (frame.arguments != arguments) {
    throw Error("function expects {} arguments, got {}", arguments, frame.arguments);
  }

  operands.AddSlots(slots);
  frame.arguments = arguments;
  frame.locals = locals;
  frame.begun = true;
}

}  // namespace lama
