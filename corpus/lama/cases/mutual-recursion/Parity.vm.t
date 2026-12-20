  $ "$LAMA_VM" "$BYTECODE_DIR/lama/cases/mutual-recursion/Parity.bc" 2>stderr
  [1]
  $ cat stderr
  $BYTECODE_DIR/lama/cases/mutual-recursion/Parity.bc: line 2: code+152: unknown or unsupported opcode 0x22
