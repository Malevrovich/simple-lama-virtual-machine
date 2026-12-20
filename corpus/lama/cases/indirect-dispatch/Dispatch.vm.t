  $ "$LAMA_VM" "$BYTECODE_DIR/lama/cases/indirect-dispatch/Dispatch.bc" 2>stderr
  [1]
  $ cat stderr
  $BYTECODE_DIR/lama/cases/indirect-dispatch/Dispatch.bc: code+9: CLOSURE is not implemented
