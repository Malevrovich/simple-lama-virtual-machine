  $ "$LAMA_VM" "$BYTECODE_DIR/lama/cases/shared-captured-array/SharedCell.bc" 2>stderr
  [1]
  $ cat stderr
  $BYTECODE_DIR/lama/cases/shared-captured-array/SharedCell.bc: code+14: unknown or unsupported opcode 0x74
