  $ "$LAMA_VM" "$BYTECODE_DIR/lama/cases/mutable-capture/Counter.bc" 2>stderr
  [1]
  $ cat stderr
  $BYTECODE_DIR/lama/cases/mutable-capture/Counter.bc: line 2: code+274: CLOSURE is not implemented
