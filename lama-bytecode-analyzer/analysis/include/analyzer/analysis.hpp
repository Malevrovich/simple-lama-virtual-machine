#pragma once

#include <cstddef>
#include <span>

#include "lama/bytecode.hpp"

namespace analyzer {

using FrequencyCallback = void (*)(std::span<const std::byte> sequence, std::size_t count);

// Calls on_frequency once per distinct instruction or pair, most frequent first.
// Each sequence borrows its bytes from code.Bytes().
void Analyze(const lama::Bytecode& code, FrequencyCallback on_frequency);

}  // namespace analyzer
