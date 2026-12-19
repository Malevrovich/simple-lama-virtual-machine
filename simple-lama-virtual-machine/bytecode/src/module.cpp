#include "lama/module.hpp"

#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

#include "binary_io/bytes.hpp"

namespace lama {

using binary_io::Parse;

namespace {

constexpr std::size_t kHeaderSize = 24;

bool InRange(std::int32_t index, std::size_t count) noexcept {
  return index >= 0 && static_cast<std::size_t>(index) < count;
}

}  // namespace

Module::~Module() {
  if (!image_.file.empty()) {
    ::munmap(image_.file.data(), image_.file.size());
  }
}

Module& Module::operator=(Module&& other) noexcept {
  Module replacement(std::move(other));
  std::swap(image_, replacement.image_);
  return *this;
}

std::variant<Module, LoadError> Module::Load(const char* path) noexcept {
  Module module;
  if (auto error = module.MapFile(path)) {
    return *error;
  }
  if (auto error = module.ReadLayout()) {
    return *error;
  }
  if (auto error = module.ValidateTables()) {
    return *error;
  }
  return module;
}

std::optional<LoadError> Module::MapFile(const char* path) noexcept {
  const int fd = ::open(path, O_RDONLY | O_NONBLOCK);
  if (fd < 0) {
    return LoadError{"cannot open file", std::nullopt, errno};
  }
  struct CloseFile {
    int fd;
    ~CloseFile() { ::close(fd); }
  } close_file{fd};

  struct stat info {};
  if (::fstat(fd, &info) < 0) {
    return LoadError{"cannot get file size", std::nullopt, errno};
  }
  if (!S_ISREG(info.st_mode)) {
    return LoadError{"expected a regular file"};
  }
  if (!std::in_range<std::ptrdiff_t>(info.st_size)) {
    return LoadError{"file is too large to map"};
  }
  if (info.st_size < kHeaderSize) {
    return LoadError{"truncated header (expected 24 bytes)", 0};
  }

  const auto size = static_cast<std::size_t>(info.st_size);
  void* data = ::mmap(nullptr, size, PROT_READ, MAP_PRIVATE, fd, 0);
  if (data == MAP_FAILED) {
    return LoadError{"cannot map file", std::nullopt, errno};
  }
  image_.file = {static_cast<std::byte*>(data), size};
  return std::nullopt;
}

std::optional<LoadError> Module::ReadLayout() noexcept {
  const auto header = image_.file.first<kHeaderSize>();
  if (std::memcmp(header.data(), "LaMa", 4) != 0) {
    return LoadError{"invalid bytecode signature (expected LaMa)", 0};
  }
  if (Parse<std::int32_t>(header.subspan<4, 4>()) != 1) {
    return LoadError{"unsupported bytecode version (expected 1)", 4};
  }

  const auto string_size = Parse<std::int32_t>(header.subspan<8, 4>());
  const auto globals = Parse<std::int32_t>(header.subspan<12, 4>());
  const auto imports = Parse<std::int32_t>(header.subspan<16, 4>());
  const auto symbols = Parse<std::int32_t>(header.subspan<20, 4>());
  if (string_size < 0) {
    return LoadError{"negative string table size", 8};
  }
  if (globals < 0) {
    return LoadError{"negative global variable count", 12};
  }
  if (imports < 0) {
    return LoadError{"negative import count", 16};
  }
  if (symbols < 0) {
    return LoadError{"negative public symbol count", 20};
  }
  image_.globals = static_cast<std::size_t>(globals);

  Bytes rest = image_.file.subspan(kHeaderSize);
  if (string_size > rest.size()) {
    return LoadError{"string table extends past end of file", 8};
  }
  image_.strings = {reinterpret_cast<const char*>(rest.data()), static_cast<std::size_t>(string_size)};
  rest = rest.subspan(image_.strings.size());

  if (imports > rest.size() / kImportSize) {
    return LoadError{"import table extends past end of file", 16};
  }
  image_.imports = rest.first(static_cast<std::size_t>(imports) * kImportSize);
  rest = rest.subspan(image_.imports.size());

  if (symbols > rest.size() / kSymbolSize) {
    return LoadError{"public symbol table extends past end of file", 20};
  }
  image_.symbols = rest.first(static_cast<std::size_t>(symbols) * kSymbolSize);
  image_.code = rest.subspan(image_.symbols.size());
  if (image_.code.empty()) {
    return LoadError{"empty code section", image_.file.size()};
  }
  return std::nullopt;
}

std::optional<LoadError> Module::ValidateTables() const noexcept {
  if (!image_.strings.empty() && image_.strings.back() != '\0') {
    return LoadError{"unterminated string table", kHeaderSize + image_.strings.size() - 1};
  }

  for (std::size_t i = 0; i < ImportCount(); ++i) {
    const auto entry = ImportEntry(i);
    if (!InRange(Parse<std::int32_t>(entry), image_.strings.size())) {
      return LoadError{"invalid import name offset", static_cast<std::size_t>(entry.data() - image_.file.data())};
    }
  }

  for (std::size_t i = 0; i < PublicSymbolCount(); ++i) {
    const auto entry = SymbolEntry(i);
    const auto record = ReadSymbol(entry);
    const auto offset = static_cast<std::size_t>(entry.data() - image_.file.data());
    if (!InRange(record.name_offset, image_.strings.size())) {
      return LoadError{"invalid public symbol name offset", offset};
    }
    switch (record.kind) {
      case PublicSymbol::Kind::Function:
        if (!InRange(record.position, image_.code.size())) {
          return LoadError{"public function offset outside code section", offset + 4};
        }
        break;
      case PublicSymbol::Kind::Global:
        if (!InRange(record.position, image_.globals)) {
          return LoadError{"public global index out of range", offset + 4};
        }
        break;
      default:
        return LoadError{"invalid public symbol kind", offset + 8};
    }
  }
  return std::nullopt;
}

}  // namespace lama
