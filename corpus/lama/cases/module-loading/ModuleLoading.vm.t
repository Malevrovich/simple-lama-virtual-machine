  $ "$LAMA_VM" "$BYTECODE_DIR/lama/cases/module-loading/ModuleLoading.bc" 2>stderr
  [1]
  $ cat stderr
  $BYTECODE_DIR/lama/cases/module-loading/ModuleLoading.bc: line 8: code+127: CLOSURE is not implemented
