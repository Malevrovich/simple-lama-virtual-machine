  $ lib="$BYTECODE_DIR/lama/cases/program-arguments"
  $ cp "$lib/Main.bc" .
  $ "$LAMA_VM" -I "$lib" ./Main.bc one "two words" ""
  ./Main.bc: line 5: CALL: unknown external function 'printf'
  [1]
