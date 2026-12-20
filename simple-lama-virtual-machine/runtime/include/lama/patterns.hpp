#pragma once

#include <cstdint>
#include <span>

#include <runtime_common.h>

#include "lama/error.hpp"
#include "lama/lama_value.hpp"

extern "C" {
aint Btag(void* value, aint tag, aint fields);
aint Barray_patt(void* value, aint length);
aint Bstring_patt(void* value, void* pattern);
aint Bstring_tag_patt(void* value);
aint Barray_tag_patt(void* value);
aint Bsexp_tag_patt(void* value);
aint Bboxed_patt(void* value);
aint Bunboxed_patt(void* value);
aint Bclosure_tag_patt(void* value);
void Bmatch_failure(void* value, char* module, aint line, aint column);
}

namespace lama {

inline LamaValue MatchesString(std::span<const LamaValue> inputs) {
  const auto pattern = inputs[1];
  // Lama's ASSERT_STRING checks an object's tag but lets integers through.
  if (pattern == 0 || IsInteger(pattern)) {
    throw Error("PATT_STR_CMP: expected a string pattern");
  }
  return Bstring_patt(reinterpret_cast<void*>(inputs[0]), reinterpret_cast<void*>(pattern));
}

inline void MatchFailure(LamaValue value, const char* module, std::uint32_t line, std::uint32_t column) {
  Bmatch_failure(reinterpret_cast<void*>(value), const_cast<char*>(module), BoxInteger(line), BoxInteger(column));
}

}  // namespace lama
