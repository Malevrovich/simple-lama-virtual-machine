set(corpus "${PROJECT_SOURCE_DIR}/corpus")
set(bytecode "${PROJECT_BINARY_DIR}/test-data/bytecode")
file(GLOB_RECURSE snapshots CONFIGURE_DEPENDS RELATIVE "${corpus}" "${corpus}/*.vm.t")
if(NOT snapshots)
    message(FATAL_ERROR "No *.vm.t snapshots in ${corpus}")
endif()

add_test(NAME prepare-lama-bytecode
    COMMAND bash "${corpus}/prepare-bytecode.sh" "${corpus}" "${bytecode}"
)
set_tests_properties(prepare-lama-bytecode PROPERTIES FIXTURES_SETUP lama_bytecode)

set(dune_workspace --root "${corpus}" --build-dir "${CMAKE_CURRENT_BINARY_DIR}/vm-golden")
add_test(NAME vm-golden
    COMMAND "${CMAKE_COMMAND}" -E env "LAMA_VM=$<TARGET_FILE:simple-lama-virtual-machine>" "BYTECODE_DIR=${bytecode}"
        "BUILD_PATH_PREFIX_MAP=$BYTECODE_DIR=${bytecode}"
        dune runtest ${dune_workspace} --force ${snapshots}
    WORKING_DIRECTORY "${corpus}"
)
set_tests_properties(vm-golden PROPERTIES FIXTURES_REQUIRED lama_bytecode TIMEOUT 60)

add_custom_target(update-goldens
    COMMAND dune promote ${dune_workspace}
    WORKING_DIRECTORY "${corpus}"
    VERBATIM
)
