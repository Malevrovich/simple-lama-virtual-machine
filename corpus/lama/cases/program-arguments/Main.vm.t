  $ lib="$BYTECODE_DIR/lama/cases/program-arguments"
  $ cp "$lib/Main.bc" .
  $ "$LAMA_VM" -I "$lib" ./Main.bc one "two words" ""
  ./Main.bc: in module Arguments: unsupported external global 'sysargs'
  [1]
