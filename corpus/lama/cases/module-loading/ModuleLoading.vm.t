  $ "$LAMA_VM" "$BYTECODE_DIR/lama/cases/module-loading/ModuleLoading.bc" 2>stderr
  [1]
  $ cat stderr
  $BYTECODE_DIR/lama/cases/module-loading/ModuleLoading.bc: code+9: unknown or unsupported opcode 0x11
