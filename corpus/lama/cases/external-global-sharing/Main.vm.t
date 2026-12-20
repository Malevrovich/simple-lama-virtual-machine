  $ "$LAMA_VM" "$BYTECODE_DIR/lama/cases/external-global-sharing/Main.bc" 2>stderr
  [1]
  $ cat stderr
  $BYTECODE_DIR/lama/cases/external-global-sharing/Main.bc: line 3: unsupported external global 'value'
