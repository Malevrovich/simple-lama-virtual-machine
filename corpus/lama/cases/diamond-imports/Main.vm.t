  $ "$LAMA_VM" "$BYTECODE_DIR/lama/cases/diamond-imports/Main.bc" 2>stderr
  10
  20
  30
  [1]
  $ cat stderr
  $BYTECODE_DIR/lama/cases/diamond-imports/Main.bc: line 4: CALL: unknown external function 'leftValue'
