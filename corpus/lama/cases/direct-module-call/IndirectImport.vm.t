  $ "$LAMA_VM" "$BYTECODE_DIR/lama/cases/direct-module-call/IndirectImport.bc" 2>stderr
  [1]
  $ cat stderr
  $BYTECODE_DIR/lama/cases/direct-module-call/IndirectImport.bc: line 3: CALLC: unknown external function 'answer'
