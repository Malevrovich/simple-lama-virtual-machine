#include "lama/instructions/control_flow.hpp"

#include <cstddef>

#include "lama/error.hpp"
#include "lama/module.hpp"
#include "lama/vm.hpp"

namespace lama {

template <>
void Call::Execute(VM& vm) {
  const auto [target, arguments] = vm.ReadOperands<Call>();
  if (target.external) {
    throw Error("CALL: external function resolution is not implemented (name offset {})", target.offset);
  }

  const auto& module = vm.CurrentModule();
  const auto code = module.Code();
  if (target.offset >= code.size() || code[target.offset] != static_cast<std::byte>(Begin::Code)) {
    throw Error("CALL: expected BEGIN at code+{}", target.offset);
  }
  vm.Call(module, target.offset, arguments);
}

}  // namespace lama
