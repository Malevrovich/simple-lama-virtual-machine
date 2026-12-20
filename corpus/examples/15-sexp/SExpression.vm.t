  $ "$LAMA_VM" "$BYTECODE_DIR/examples/15-sexp/SExpression.bc" 2>stderr
  [1]
  $ cat stderr
  $BYTECODE_DIR/examples/15-sexp/SExpression.bc: code+19: unknown or unsupported opcode 0x12
