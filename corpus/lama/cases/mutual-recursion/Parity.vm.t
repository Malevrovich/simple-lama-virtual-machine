  $ "$LAMA_VM" "$BYTECODE_DIR/lama/cases/mutual-recursion/Parity.bc" 2>stderr
  [1]
  $ cat stderr
  $BYTECODE_DIR/lama/cases/mutual-recursion/Parity.bc: code+152: unknown or unsupported opcode 0x22
