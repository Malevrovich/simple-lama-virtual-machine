#pragma once

#include <span>

#include <runtime_common.h>

#include "lama/closure_entry.hpp"
#include "lama/error.hpp"
#include "lama/lama_value.hpp"

extern "C" {
void* Barray(aint* arguments, aint count);
void* Bsexp(aint* arguments, aint count);
void* Bstring(aint* arguments);
aint LtagHash(char* name);
aint Llength(void* object);
aint LkindOf(void* object);
void* Belem(void* object, aint index);
void* Bsta(void* object, aint index, void* value);
}

namespace lama {

template <auto Constructor>
LamaValue BuildFromStack(std::span<LamaValue> inputs) {
  return reinterpret_cast<LamaValue>(Constructor(inputs.data(), BoxInteger(inputs.size())));
}

inline LamaValue MakeString(const char* literal) {
  auto address = reinterpret_cast<aint>(literal);
  return reinterpret_cast<LamaValue>(Bstring(&address));
}

inline LamaValue TagHash(const char* name) {
  // LtagHash only reads the name, which may be in a read-only module mapping.
  return LtagHash(const_cast<char*>(name));
}

inline LamaValue ObjectLength(LamaValue object) {
  if (object == 0) {
    throw Error("null object");
  }
  return Llength(reinterpret_cast<void*>(object));
}

inline void* RequireElement(LamaValue object, LamaValue index) {
  const auto position = UnboxInteger(index);
  const auto length = UNBOX(ObjectLength(object));
  if (position < 0 || position >= length) {
    throw Error("element index {} out of range (length {})", position, length);
  }
  return reinterpret_cast<void*>(object);
}

inline LamaValue ReadElement(std::span<const LamaValue> inputs) {
  auto* object = RequireElement(inputs[0], inputs[1]);
  const auto value = reinterpret_cast<LamaValue>(Belem(object, inputs[1]));
  if (inputs[1] == BoxInteger(0) && LkindOf(object) == CLOSURE_TAG) {
    return BoxInteger(ClosureEntry::Unpack(value).reference);
  }
  return value;
}

inline LamaValue WriteElement(std::span<const LamaValue> inputs) {
  auto* object = RequireElement(inputs[0], inputs[1]);
  const auto value = inputs[2];
  const auto kind = LkindOf(object);
  if (kind == CLOSURE_TAG && inputs[1] == BoxInteger(0)) {
    throw Error("STA: cannot overwrite closure field 0");
  }
  if (kind == STRING_TAG && !IsInteger(value)) {
    throw Error("expected an integer for a string element");
  }
  Bsta(object, inputs[1], reinterpret_cast<void*>(value));
  return value;
}

}  // namespace lama
