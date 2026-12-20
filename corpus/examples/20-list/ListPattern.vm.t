  $ "$LAMA_VM" "$BYTECODE_DIR/examples/20-list/ListPattern.bc" 2>stderr
  [1]
  $ cat stderr
  $BYTECODE_DIR/examples/20-list/ListPattern.bc: line 2: code+132: unknown or unsupported opcode 0x57
