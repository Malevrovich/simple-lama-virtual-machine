  $ "$LAMA_VM" "$BYTECODE_DIR/lama/cases/nested-patterns/Unpack.bc" 2>stderr
  [1]
  $ cat stderr
  $BYTECODE_DIR/lama/cases/nested-patterns/Unpack.bc: code+29: unknown or unsupported opcode 0x74
