  $ lib="$BYTECODE_DIR/lama/cases/program-arguments"
  $ cp "$lib/Main.bc" .
  $ "$LAMA_VM" -I "$lib" ./Main.bc one "two words" ""
  Usage: simple-lama-virtual-machine <module.bc>
  [1]
