#pragma once

#include "lama/instructions/arithmetic.hpp"    // IWYU pragma: export
#include "lama/instructions/calls.hpp"         // IWYU pragma: export
#include "lama/instructions/closures.hpp"      // IWYU pragma: export
#include "lama/instructions/control_flow.hpp"  // IWYU pragma: export
#include "lama/instructions/objects.hpp"       // IWYU pragma: export
#include "lama/instructions/patterns.hpp"      // IWYU pragma: export
#include "lama/instructions/values.hpp"        // IWYU pragma: export
#include "lama/instructions/variables.hpp"     // IWYU pragma: export

namespace lama {

template <typename... Instructions>
struct InstructionList {};

// clang-format off
using ExecutableInstructions = InstructionList<
    Add, Sub, Mul, Div, Mod,
    Lt, Le, Gt, Ge, Eq, Ne,
    And, Or,

    Const, String, BuildSexp,
    StoreElement,
    Jump, End,
    Drop, Dup, Swap,
    LoadElement,

    LoadGlobal, LoadLocal, LoadArgument, LoadCapture,
    StoreGlobal, StoreLocal, StoreArgument, StoreCapture,

    JumpZero, JumpNonzero,
    Begin, BeginClosure,
    Closure, CallClosure, Call,
    MatchTag, MatchArray,
    Fail, FailKeep,
    Line,

    MatchString,
    IsString, IsArray, IsSexp,
    IsBoxed, IsUnboxed, IsClosure,

    BuildArray
>;
// clang-format on

}  // namespace lama
