  $ "$LAMA_VM" "$BYTECODE_DIR/examples/02-arithmetic/Arithmetic.bc" 2>stderr
  [1]
  $ cat stderr
  $BYTECODE_DIR/examples/02-arithmetic/Arithmetic.bc: code+24: unknown or unsupported opcode 0x01
