  $ "$LAMA_VM" "$BYTECODE_DIR/lama/cases/nested-patterns/Unpack.bc" 2>stderr
  [1]
  $ cat stderr
  $BYTECODE_DIR/lama/cases/nested-patterns/Unpack.bc: line 2: code+159: unknown or unsupported opcode 0x57
