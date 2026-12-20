  $ "$LAMA_VM" "$BYTECODE_DIR/lama/cases/diamond-imports/Main.bc" 2>stderr
  [1]
  $ cat stderr
  $BYTECODE_DIR/lama/cases/diamond-imports/Main.bc: CALL: unknown external function 'leftValue'
