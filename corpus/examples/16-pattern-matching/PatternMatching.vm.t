  $ "$LAMA_VM" "$BYTECODE_DIR/examples/16-pattern-matching/PatternMatching.bc" 2>stderr
  [1]
  $ cat stderr
  $BYTECODE_DIR/examples/16-pattern-matching/PatternMatching.bc: line 9: code+29: unknown or unsupported opcode 0x12
