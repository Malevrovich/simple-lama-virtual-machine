  $ "$LAMA_VM" "$BYTECODE_DIR/examples/20-list/ListPattern.bc" 2>stderr
  [1]
  $ cat stderr
  $BYTECODE_DIR/examples/20-list/ListPattern.bc: code+24: unknown or unsupported opcode 0x12
