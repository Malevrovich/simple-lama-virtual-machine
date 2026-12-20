  $ "$LAMA_VM" "$BYTECODE_DIR/lama/cases/empty-and-singleton-array/Sum.bc" 2>stderr
  [1]
  $ cat stderr
  $BYTECODE_DIR/lama/cases/empty-and-singleton-array/Sum.bc: line 10: code+19: unknown or unsupported opcode 0x74
