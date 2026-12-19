#include "lama/vm.hpp"

#include "lama/module.hpp"

namespace lama {

VM::VM(const Module& module)
    : module_(&module),
      reader_(module.Code()),
      values_(module.GlobalCount()),
      globals_(values_.GlobalSlots()),
      operands_(values_.StackSlots()) {}

}  // namespace lama
