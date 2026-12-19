#pragma once

#include "lama/bytecode_reader.hpp"

namespace lama {

class VM {
 public:
  explicit VM(BytecodeReader::Bytes code) : reader_(code) {}

  BytecodeReader& Reader() noexcept { return reader_; }

  template <typename Instruction>
  auto ReadOperands();

 private:
  BytecodeReader reader_;
};

template <typename Instruction>
auto VM::ReadOperands() {
  return reader_.Read<typename Instruction::Operands>();
}

}  // namespace lama
