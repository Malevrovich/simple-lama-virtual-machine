#pragma once

#include <algorithm>
#include <array>
#include <bit>
#include <concepts>
#include <cstddef>
#include <cstring>
#include <span>
#include <type_traits>

namespace lama::binary_io {
namespace detail {

template <std::size_t Size>
std::array<std::byte, Size> ReadNativeUnsafe(const std::byte* source) noexcept {
  std::array<std::byte, Size> bytes;
  std::memcpy(bytes.data(), source, Size);
  return bytes;
}

template <std::size_t Size>
void ConvertByteOrder(std::array<std::byte, Size>& bytes) noexcept {
  if constexpr (std::endian::native == std::endian::big) {
    std::reverse(bytes.begin(), bytes.end());
  }
}

}  // namespace detail

template <std::integral T>
  requires(!std::same_as<std::remove_cv_t<T>, bool>)
T Parse(std::span<const std::byte, sizeof(T)> source) noexcept {
  auto bytes = detail::ReadNativeUnsafe<sizeof(T)>(source.data());
  detail::ConvertByteOrder(bytes);
  return std::bit_cast<T>(bytes);
}

}  // namespace lama::binary_io
