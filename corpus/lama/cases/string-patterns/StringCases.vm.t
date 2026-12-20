  $ "$LAMA_VM" "$BYTECODE_DIR/lama/cases/string-patterns/StringCases.bc" 2>stderr
  [1]
  $ cat stderr
  $BYTECODE_DIR/lama/cases/string-patterns/StringCases.bc: line 2: code+126: unknown or unsupported opcode 0x60
