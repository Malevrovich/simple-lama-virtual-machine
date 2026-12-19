#pragma once

#include <algorithm>
#include <array>
#include <exception>
#include <format>
#include <iterator>
#include <utility>

namespace lama {

class Error final : public std::exception {
 public:
  template <typename... Args>
  explicit Error(std::format_string<Args...> fmt, Args&&... args) noexcept;

  const char* what() const noexcept override { return message_.data(); }

 private:
  std::array<char, 256> message_{};
};

template <typename... Args>
Error::Error(std::format_string<Args...> fmt, Args&&... args) noexcept {
  try {
    const auto limit = std::ssize(message_) - 1;
    const auto [out, size] = std::format_to_n(message_.data(), limit, fmt, std::forward<Args>(args)...);
    *out = '\0';

    if (size > limit) {
      std::copy_n("...", 3, out - 3);
    }
  } catch (...) {
    std::ranges::copy("failed to format diagnostic", message_.begin());
  }
}

}  // namespace lama
