#pragma once

#include "lama/instructions/closures.hpp"      // IWYU pragma: export
#include "lama/instructions/control_flow.hpp"  // IWYU pragma: export
#include "lama/instructions/values.hpp"        // IWYU pragma: export

namespace lama {

template <typename... Instructions>
struct InstructionList {};

using ExecutableInstructions = InstructionList<Const, End, Begin, Call, Line>;

}  // namespace lama
