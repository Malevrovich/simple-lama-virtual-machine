  $ "$LAMA_VM" "$BYTECODE_DIR/lama/cases/variadic-printf/VariadicPrintf.bc" 2>stderr
  [1]
  $ cat stderr
  $BYTECODE_DIR/lama/cases/variadic-printf/VariadicPrintf.bc: line 1: CALL: unknown external function 'printf'
