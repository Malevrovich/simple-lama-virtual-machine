#pragma once

#include <algorithm>
#include <array>
#include <cstdint>
#include <exception>
#include <format>
#include <iterator>
#include <limits.h>
#include <optional>
#include <string_view>
#include <utility>

namespace lama {

class Error final : public std::exception {
 public:
  template <typename... Args>
  explicit Error(std::format_string<Args...> fmt, Args&&... args) noexcept;

  const char* what() const noexcept override { return message_.data(); }
  const char* ModuleName() const noexcept { return module_.front() ? module_.data() : nullptr; }
  void SetModuleName(std::string_view name) noexcept { module_[name.copy(module_.data(), NAME_MAX)] = '\0'; }
  std::optional<std::uint32_t> Line() const noexcept { return line_; }
  void SetLine(std::optional<std::uint32_t> line) noexcept { line_ = line; }

 private:
  std::array<char, 256> message_{};
  std::array<char, NAME_MAX + 1> module_{};
  std::optional<std::uint32_t> line_;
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
