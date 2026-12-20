  $ "$LAMA_VM" "$BYTECODE_DIR/bytecode/external-global.bc" 2>stderr
  [1]
  $ cat stderr
  $BYTECODE_DIR/bytecode/external-global.bc: unsupported external global 'sysargs'
