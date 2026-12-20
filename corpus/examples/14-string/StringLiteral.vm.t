  $ "$LAMA_VM" "$BYTECODE_DIR/examples/14-string/StringLiteral.bc" 2>stderr
  [1]
  $ cat stderr
  $BYTECODE_DIR/examples/14-string/StringLiteral.bc: code+9: unknown or unsupported opcode 0x11
