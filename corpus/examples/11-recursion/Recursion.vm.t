  $ "$LAMA_VM" "$BYTECODE_DIR/examples/11-recursion/Recursion.bc" 2>stderr
  [1]
  $ cat stderr
  $BYTECODE_DIR/examples/11-recursion/Recursion.bc: code+86: unknown or unsupported opcode 0x22
