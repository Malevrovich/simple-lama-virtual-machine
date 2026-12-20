#include "lama/module.hpp"

#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <optional>
#include <string_view>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include <utility>

#include "binary_io/bytes.hpp"
#include "lama/error.hpp"
#include "lama/opcode.hpp"

namespace lama {

using binary_io::Parse;

namespace {

constexpr std::size_t kHeaderSize = 24;

bool InRange(std::int32_t index, std::size_t count) noexcept {
  return index >= 0 && static_cast<std::size_t>(index) < count;
}

[[noreturn]] void ThrowSystemError(std::string_view message) {
  const int code = errno;
  throw Error("{}: {}", message, std::strerror(code));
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

Module Module::Load(const char* path) {
  auto module = TryLoad(path);
  if (!module) {
    throw Error("cannot open file: {}", std::strerror(ENOENT));
  }
  return std::move(*module);
}

std::optional<Module> Module::TryLoad(const char* path) {
  const int fd = ::open(path, O_RDONLY | O_NONBLOCK);
  if (fd < 0) {
    if (errno == ENOENT) {
      return std::nullopt;
    }
    ThrowSystemError("cannot open file");
  }

  struct CloseFile {
    int fd;
    ~CloseFile() { ::close(fd); }
  } close_file{fd};

  Module module;
  module.MapFile(fd);
  module.SetName(path);
  module.ReadLayout();
  module.ValidateTables();
  return module;
}

void Module::SetName(std::string_view path) {
  const auto slash = path.rfind('/');
  if (slash != std::string_view::npos) {
    path.remove_prefix(slash + 1);
  }
  if (path.ends_with(".bc")) {
    path.remove_suffix(3);
  }
  if (path.size() > NAME_MAX) {
    throw Error("module name too long");
  }
  path.copy(image_.name.data(), path.size());
}

void Module::MapFile(int fd) {
  struct stat info {};
  if (::fstat(fd, &info) < 0) {
    ThrowSystemError("cannot get file size");
  }
  if (!S_ISREG(info.st_mode)) {
    throw Error("expected a regular file");
  }
  if (info.st_size < kHeaderSize) {
    throw Error("byte 0: truncated header (expected {} bytes)", kHeaderSize);
  }

  const auto size = static_cast<std::size_t>(info.st_size);
  void* data = ::mmap(nullptr, size, PROT_READ, MAP_PRIVATE, fd, 0);
  if (data == MAP_FAILED) {
    ThrowSystemError("cannot map file");
  }
  image_.file = {static_cast<std::byte*>(data), size};
}

void Module::ReadLayout() {
  const auto header = image_.file.first<kHeaderSize>();
  if (std::memcmp(header.data(), "LaMa", 4) != 0) {
    throw Error("byte 0: invalid bytecode signature (expected LaMa)");
  }
  if (Parse<std::int32_t>(header.subspan<4, 4>()) != 1) {
    throw Error("byte 4: unsupported bytecode version (expected 1)");
  }

  const auto string_size = Parse<std::int32_t>(header.subspan<8, 4>());
  const auto globals = Parse<std::int32_t>(header.subspan<12, 4>());
  const auto imports = Parse<std::int32_t>(header.subspan<16, 4>());
  const auto symbols = Parse<std::int32_t>(header.subspan<20, 4>());
  if (string_size < 0) {
    throw Error("byte 8: negative string table size");
  }
  if (globals < 0) {
    throw Error("byte 12: negative global variable count");
  }
  if (imports < 0) {
    throw Error("byte 16: negative import count");
  }
  if (symbols < 0) {
    throw Error("byte 20: negative public symbol count");
  }
  image_.globals = static_cast<std::size_t>(globals);

  Bytes rest = image_.file.subspan(kHeaderSize);
  if (string_size > rest.size()) {
    throw Error("byte 8: string table extends past end of file");
  }
  image_.strings = {reinterpret_cast<const char*>(rest.data()), static_cast<std::size_t>(string_size)};
  rest = rest.subspan(image_.strings.size());

  if (imports > rest.size() / kImportSize) {
    throw Error("byte 16: import table extends past end of file");
  }
  image_.imports = rest.first(static_cast<std::size_t>(imports) * kImportSize);
  rest = rest.subspan(image_.imports.size());

  if (symbols > rest.size() / kSymbolSize) {
    throw Error("byte 20: public symbol table extends past end of file");
  }
  image_.symbols = rest.first(static_cast<std::size_t>(symbols) * kSymbolSize);
  image_.code = rest.subspan(image_.symbols.size());
  if (image_.code.empty()) {
    throw Error("byte {}: empty code section", image_.file.size());
  }
  if (image_.code.back() != static_cast<std::byte>(Opcode::END_OF_FILE)) {
    throw Error("byte {}: code section must end with EOF (0xFF)", image_.file.size() - 1);
  }
}

void Module::ValidateTables() const {
  if (!image_.strings.empty() && image_.strings.back() != '\0') {
    throw Error("byte {}: unterminated string table", kHeaderSize + image_.strings.size() - 1);
  }

  for (std::size_t i = 0; i < ImportCount(); ++i) {
    const auto entry = ImportEntry(i);
    if (!InRange(Parse<std::int32_t>(entry), image_.strings.size())) {
      throw Error("byte {}: invalid import name offset", entry.data() - image_.file.data());
    }
  }

  for (std::size_t i = 0; i < PublicSymbolCount(); ++i) {
    const auto entry = SymbolEntry(i);
    const auto record = ReadSymbol(entry);
    const auto offset = static_cast<std::size_t>(entry.data() - image_.file.data());
    if (!InRange(record.name_offset, image_.strings.size())) {
      throw Error("byte {}: invalid public symbol name offset", offset);
    }
    switch (record.kind) {
      case PublicSymbol::Kind::Function:
        if (!InRange(record.position, image_.code.size())) {
          throw Error("byte {}: public function offset outside code section", offset + 4);
        }
        break;
      case PublicSymbol::Kind::Global:
        if (!InRange(record.position, image_.globals)) {
          throw Error("byte {}: public global index out of range", offset + 4);
        }
        break;
      default:
        throw Error("byte {}: invalid public symbol kind", offset + 8);
    }
  }
}

}  // namespace lama
