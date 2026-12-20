#pragma once

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <span>
#include <tuple>
#include <type_traits>

#include "binary_io/bytes.hpp"
#include "lama/error.hpp"

namespace lama {

using Int32 = std::int32_t;
using Uint32 = std::uint32_t;

struct Reference {
  Int32 value;

  bool IsExternal() const noexcept { return value < 0; }
  Uint32 Offset() const noexcept;
};

class BytecodeReader {
 public:
  using Bytes = std::span<const std::byte>;

  explicit BytecodeReader(Bytes buffer, std::size_t ip = 0) { Reset(buffer, ip); }

  std::size_t IP() const noexcept { return ip_; }
  void Seek(std::size_t ip) { Reset(buffer_, ip); }
  void Reset(Bytes buffer, std::size_t ip = 0);

  template <typename T>
  T Read();

 private:
  template <std::integral T>
  T ReadValue(std::type_identity<T>);

  Uint32 ReadValue(std::type_identity<Uint32>);
  Reference ReadValue(std::type_identity<Reference>);

  template <typename... Ts>
  std::tuple<Ts...> ReadValue(std::type_identity<std::tuple<Ts...>>);

  Bytes buffer_;
  std::size_t ip_;
};

inline Uint32 Reference::Offset() const noexcept {
  // Add before negating so INT32_MIN is representable.
  return static_cast<Uint32>(IsExternal() ? -(value + 1) : value);
}

inline void BytecodeReader::Reset(Bytes buffer, std::size_t ip) {
  if (ip >= buffer.size()) {
    throw Error("IP {} outside code section ({} bytes)", ip, buffer.size());
  }
  buffer_ = buffer;
  ip_ = ip;
}

template <typename T>
T BytecodeReader::Read() {
  return ReadValue(std::type_identity<std::remove_cv_t<T>>{});
}

template <std::integral T>
T BytecodeReader::ReadValue(std::type_identity<T>) {
  const auto remaining = buffer_.size() - ip_;
  if (remaining < sizeof(T)) {
    throw Error("code+{}: truncated bytecode (bytes needed: {}, available: {})", ip_, sizeof(T), remaining);
  }

  const auto bytes = buffer_.subspan(ip_).first<sizeof(T)>();
  ip_ += sizeof(T);
  return binary_io::Parse<T>(bytes);
}

inline Uint32 BytecodeReader::ReadValue(std::type_identity<Uint32>) {
  const auto ip = IP();
  const auto value = Read<Int32>();
  if (value < 0) {
    throw Error("code+{}: expected a non-negative integer, got {}", ip, value);
  }
  return static_cast<Uint32>(value);
}

inline Reference BytecodeReader::ReadValue(std::type_identity<Reference>) { return Reference{Read<Int32>()}; }

template <typename... Ts>
std::tuple<Ts...> BytecodeReader::ReadValue(std::type_identity<std::tuple<Ts...>>) {
  // Braced initialization sequences the reads in bytecode order.
  return {Read<Ts>()...};
}

}  // namespace lama
