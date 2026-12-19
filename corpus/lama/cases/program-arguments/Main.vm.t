  $ lib="$BYTECODE_DIR/lama/cases/program-arguments"
  $ cp "$lib/Main.bc" .
  $ "$LAMA_VM" -I "$lib" ./Main.bc one "two words" ""
  simple-lama-virtual-machine: interpreter not implemented yet
  [1]
