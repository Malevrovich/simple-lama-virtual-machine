  $ "$LAMA_VM" "$BYTECODE_DIR/lama/cases/variadic-printf/IndirectPrintf.bc" 2>stderr
  [1]
  $ cat stderr
  $BYTECODE_DIR/lama/cases/variadic-printf/IndirectPrintf.bc: code+9: CLOSURE is not implemented
