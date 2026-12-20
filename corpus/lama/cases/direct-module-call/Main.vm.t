  $ "$LAMA_VM" "$BYTECODE_DIR/lama/cases/direct-module-call/Main.bc" 2>stderr
  [1]
  $ cat stderr
  $BYTECODE_DIR/lama/cases/direct-module-call/Main.bc: CALL: unknown external function 'answer'
