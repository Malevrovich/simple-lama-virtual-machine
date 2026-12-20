  $ "$LAMA_VM" "$BYTECODE_DIR/bytecode/string-table-suffix.bc" 2>stderr
  [1]
  $ cat stderr
  $BYTECODE_DIR/bytecode/string-table-suffix.bc: code+9: unknown or unsupported opcode 0x11
