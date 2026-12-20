  $ "$LAMA_VM" "$BYTECODE_DIR/examples/05-comparisons/Comparisons.bc" 2>stderr
  [1]
  $ cat stderr
  $BYTECODE_DIR/examples/05-comparisons/Comparisons.bc: line 1: code+24: unknown or unsupported opcode 0x06
