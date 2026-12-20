  $ "$LAMA_VM" "$BYTECODE_DIR/examples/19-higher-order/HigherOrder.bc" 2>stderr
  [1]
  $ cat stderr
  $BYTECODE_DIR/examples/19-higher-order/HigherOrder.bc: code+19: CLOSURE is not implemented
