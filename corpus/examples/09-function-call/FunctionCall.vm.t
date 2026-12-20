  $ "$LAMA_VM" "$BYTECODE_DIR/examples/09-function-call/FunctionCall.bc" 2>stderr
  [1]
  $ cat stderr
  $BYTECODE_DIR/examples/09-function-call/FunctionCall.bc: line 1: code+96: unknown or unsupported opcode 0x22
