  $ "$LAMA_VM" "$BYTECODE_DIR/examples/10-local-variable/LocalVariable.bc" 2>stderr
  [1]
  $ cat stderr
  $BYTECODE_DIR/examples/10-local-variable/LocalVariable.bc: code+88: unknown or unsupported opcode 0x22
