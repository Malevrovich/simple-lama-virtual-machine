#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <limits.h>
#include <optional>
#include <span>
#include <string_view>
#include <utility>

#include "binary_io/bytes.hpp"
#include "lama/error.hpp"

namespace lama {

struct PublicSymbol {
  enum class Kind : std::uint8_t { Function = 0, Global = 1 };

  std::string_view name;
  Kind kind;
  std::size_t position;  // Code offset in bytes for functions, global slot index for variables.
};

// Views borrow the mapping. Do not modify or truncate the file while mapped.
class Module {
 public:
  static Module Load(const char* path);
  // Only a missing file (ENOENT) permits trying another search path.
  static std::optional<Module> TryLoad(const char* path);

  Module(Module&& other) noexcept : image_(std::exchange(other.image_, {})) {}
  Module& operator=(Module&& other) noexcept;
  ~Module();

  const char* Name() const noexcept { return image_.name.data(); }
  std::size_t GlobalCount() const noexcept { return image_.globals; }
  std::size_t ImportCount() const noexcept { return image_.imports.size() / kImportSize; }
  std::size_t PublicSymbolCount() const noexcept { return image_.symbols.size() / kSymbolSize; }
  std::span<const std::byte> Code() const noexcept { return image_.code; }
  std::span<const std::byte> CodeWithoutEof() const noexcept { return image_.code.first(image_.code.size() - 1); }

  void CheckGlobalIndex(std::size_t index) const;
  void CheckStringOffset(std::size_t offset, std::string_view description, std::string_view command) const;
  std::string_view RequireString(std::size_t offset, std::string_view description, std::string_view command) const;
  std::optional<std::string_view> ImportAt(std::size_t index) const noexcept;
  std::optional<PublicSymbol> PublicSymbolAt(std::size_t index) const noexcept;

  // visit(offset) receives each exported function's byte offset in the code section.
  template <typename Visitor>
  void ForEachPublicFunction(Visitor visit) const;

 private:
  using Bytes = std::span<const std::byte>;
  static constexpr std::size_t kImportSize = 4;
  static constexpr std::size_t kSymbolSize = 9;

  struct Image {
    std::array<char, NAME_MAX + 1> name{};
    std::span<std::byte> file;
    std::size_t globals = 0;
    std::span<const char> strings;
    Bytes imports;
    Bytes symbols;
    Bytes code;
  };

  struct SymbolRecord {
    std::int32_t name_offset;
    std::int32_t position;
    PublicSymbol::Kind kind;
  };

  friend struct LoadedModule;
  Module() = default;
  void SetName(std::string_view path);
  void MapFile(int fd);
  void ReadLayout();
  void ValidateTables() const;

  auto ImportEntry(std::size_t index) const noexcept;
  auto SymbolEntry(std::size_t index) const noexcept;
  static SymbolRecord ReadSymbol(std::span<const std::byte, kSymbolSize> entry) noexcept;

  Image image_;
};

inline auto Module::ImportEntry(std::size_t index) const noexcept {
  return image_.imports.subspan(index * kImportSize).first<kImportSize>();
}

inline auto Module::SymbolEntry(std::size_t index) const noexcept {
  return image_.symbols.subspan(index * kSymbolSize).first<kSymbolSize>();
}

inline Module::SymbolRecord Module::ReadSymbol(std::span<const std::byte, kSymbolSize> entry) noexcept {
  using binary_io::Parse;

  return {.name_offset = Parse<std::int32_t>(entry.first<4>()),
          .position = Parse<std::int32_t>(entry.subspan<4, 4>()),
          .kind = static_cast<PublicSymbol::Kind>(entry[8])};
}

inline void Module::CheckGlobalIndex(std::size_t index) const {
  if (index >= GlobalCount()) {
    throw Error("global index {} out of range ({} globals)", index, GlobalCount());
  }
}

inline void Module::CheckStringOffset(std::size_t offset, std::string_view description,
                                      std::string_view command) const {
  if (offset >= image_.strings.size()) {
    throw Error("{}: {} offset {} outside string table", command, description, offset);
  }
}

inline std::string_view Module::RequireString(std::size_t offset, std::string_view description,
                                              std::string_view command) const {
  CheckStringOffset(offset, description, command);
  return std::string_view(image_.strings.data() + offset);
}

inline std::optional<std::string_view> Module::ImportAt(std::size_t index) const noexcept {
  using binary_io::Parse;

  if (index >= ImportCount()) {
    return std::nullopt;
  }
  const auto offset = Parse<std::int32_t>(ImportEntry(index));
  return std::string_view(image_.strings.data() + offset);
}

inline std::optional<PublicSymbol> Module::PublicSymbolAt(std::size_t index) const noexcept {
  if (index >= PublicSymbolCount()) {
    return std::nullopt;
  }
  const auto record = ReadSymbol(SymbolEntry(index));
  return PublicSymbol{image_.strings.data() + record.name_offset, record.kind,
                      static_cast<std::size_t>(record.position)};
}

template <typename Visitor>
void Module::ForEachPublicFunction(Visitor visit) const {
  static_assert(requires { visit(std::size_t{}); }, "Expected visit(code_offset)");

  for (std::size_t i = 0; i < PublicSymbolCount(); ++i) {
    const auto record = ReadSymbol(SymbolEntry(i));
    if (record.kind == PublicSymbol::Kind::Function) {
      visit(static_cast<std::size_t>(record.position));
    }
  }
}

}  // namespace lama
