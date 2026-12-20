  $ "$LAMA_VM" "$BYTECODE_DIR/examples/13-array-mutation/ArrayMutation.bc" 2>stderr
  [1]
  $ cat stderr
  $BYTECODE_DIR/examples/13-array-mutation/ArrayMutation.bc: code+19: unknown or unsupported opcode 0x74
