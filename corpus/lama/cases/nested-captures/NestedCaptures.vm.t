  $ "$LAMA_VM" "$BYTECODE_DIR/lama/cases/nested-captures/NestedCaptures.bc" 2>stderr
  [1]
  $ cat stderr
  $BYTECODE_DIR/lama/cases/nested-captures/NestedCaptures.bc: line 6: code+121: CLOSURE is not implemented
