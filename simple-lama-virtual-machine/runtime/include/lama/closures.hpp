#pragma once

#include <cstddef>
#include <span>

#include <runtime_common.h>

#include "lama/closure_entry.hpp"
#include "lama/error.hpp"
#include "lama/lama_value.hpp"
#include "lama/objects.hpp"

extern "C" void* Bclosure(aint* arguments, aint captures);

namespace lama {

inline LamaValue MakeClosure(std::span<LamaValue> inputs) {
  // Bclosure counts only captures, excluding the entry in field zero.
  return reinterpret_cast<LamaValue>(Bclosure(inputs.data(), BoxInteger(inputs.size() - 1)));
}

inline ClosureEntry ClosureTarget(LamaValue value) {
  auto* closure = reinterpret_cast<void*>(value);
  if (!closure || LkindOf(closure) != CLOSURE_TAG) {
    throw Error("CALLC: expected a closure");
  }
  return ClosureEntry::Unpack(reinterpret_cast<LamaValue>(Belem(closure, BoxInteger(0))));
}

inline std::size_t CaptureCount(LamaValue closure) {
  return static_cast<std::size_t>(UnboxInteger(ObjectLength(closure))) - 1;
}

inline LamaValue CaptureIndex(LamaValue closure, std::size_t index) {
  const auto count = CaptureCount(closure);
  if (index >= count) {
    throw Error("capture index {} out of range ({} captures)", index, count);
  }
  return BoxInteger(index + 1);
}

inline LamaValue ReadCapture(LamaValue closure, std::size_t index) {
  return reinterpret_cast<LamaValue>(Belem(reinterpret_cast<void*>(closure), CaptureIndex(closure, index)));
}

inline void WriteCapture(LamaValue closure, std::size_t index, LamaValue value) {
  Bsta(reinterpret_cast<void*>(closure), CaptureIndex(closure, index), reinterpret_cast<void*>(value));
}

}  // namespace lama
