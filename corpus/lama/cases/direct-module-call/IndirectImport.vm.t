  $ "$LAMA_VM" "$BYTECODE_DIR/lama/cases/direct-module-call/IndirectImport.bc" 2>stderr
  [1]
  $ cat stderr
  $BYTECODE_DIR/lama/cases/direct-module-call/IndirectImport.bc: code+9: CLOSURE is not implemented
