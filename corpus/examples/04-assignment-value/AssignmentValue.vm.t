  $ "$LAMA_VM" "$BYTECODE_DIR/examples/04-assignment-value/AssignmentValue.bc" 2>stderr
  [1]
  $ cat stderr
  $BYTECODE_DIR/examples/04-assignment-value/AssignmentValue.bc: line 1: code+19: unknown or unsupported opcode 0x40
