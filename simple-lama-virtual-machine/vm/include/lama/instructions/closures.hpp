#pragma once

#include "lama/instructions/op.hpp"

namespace lama {

using Closure = Op<Opcode::CLOSURE>;

template <>
void Closure::Execute(VM& vm);

}  // namespace lama
