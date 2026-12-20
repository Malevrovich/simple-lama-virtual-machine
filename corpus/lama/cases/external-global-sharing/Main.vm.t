  $ "$LAMA_VM" "$BYTECODE_DIR/lama/cases/external-global-sharing/Main.bc" 2>stderr
  [1]
  $ cat stderr
  $BYTECODE_DIR/lama/cases/external-global-sharing/Main.bc: line 3: code+19: unknown or unsupported opcode 0x20
