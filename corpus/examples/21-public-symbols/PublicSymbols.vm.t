  $ "$LAMA_VM" "$BYTECODE_DIR/examples/21-public-symbols/PublicSymbols.bc" 2>stderr
  [1]
  $ cat stderr
  $BYTECODE_DIR/examples/21-public-symbols/PublicSymbols.bc: line 1: code+19: unknown or unsupported opcode 0x40
