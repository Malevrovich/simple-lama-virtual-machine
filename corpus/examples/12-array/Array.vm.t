  $ "$LAMA_VM" "$BYTECODE_DIR/examples/12-array/Array.bc" 2>stderr
  [1]
  $ cat stderr
  $BYTECODE_DIR/examples/12-array/Array.bc: code+24: unknown or unsupported opcode 0x74
