  $ "$LAMA_VM" "$BYTECODE_DIR/lama/cases/nested-captures/NestedCaptures.bc" 2>stderr
  [1]
  $ cat stderr
  $BYTECODE_DIR/lama/cases/nested-captures/NestedCaptures.bc: code+94: unknown or unsupported opcode 0x22
