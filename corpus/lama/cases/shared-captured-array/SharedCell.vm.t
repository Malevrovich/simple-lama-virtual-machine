  $ "$LAMA_VM" "$BYTECODE_DIR/lama/cases/shared-captured-array/SharedCell.bc" 2>stderr
  [1]
  $ cat stderr
  $BYTECODE_DIR/lama/cases/shared-captured-array/SharedCell.bc: line 5: code+160: CLOSURE is not implemented
