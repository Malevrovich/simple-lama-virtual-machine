set(LAMA_RUNTIME_SOURCE_DIR "${PROJECT_SOURCE_DIR}/Lama/runtime" CACHE PATH "Lama runtime sources and headers")
set(LAMA_RUNTIME_ARCHIVE "" CACHE FILEPATH "Prebuilt Lama runtime.a (optional)")

set(runtime_archive "${LAMA_RUNTIME_ARCHIVE}")
if(NOT runtime_archive)
    find_program(LAMA_RUNTIME_MAKE NAMES gmake make REQUIRED)
    set(runtime_build_dir "${PROJECT_BINARY_DIR}/lama-runtime")
    set(runtime_archive "${runtime_build_dir}/runtime.a")
    file(GLOB runtime_sources CONFIGURE_DEPENDS
        "${LAMA_RUNTIME_SOURCE_DIR}/*.c"
        "${LAMA_RUNTIME_SOURCE_DIR}/*.h"
        "${LAMA_RUNTIME_SOURCE_DIR}/*.S"
    )
    add_custom_command(
        OUTPUT "${runtime_archive}"
        # The upstream Makefile omits some header dependencies.
        COMMAND "${LAMA_RUNTIME_MAKE}" -B "CC=${CMAKE_C_COMPILER}" LAMA_ENV=0 "BUILD_DIR=${runtime_build_dir}"
        DEPENDS "${LAMA_RUNTIME_SOURCE_DIR}/Makefile" ${runtime_sources}
        WORKING_DIRECTORY "${LAMA_RUNTIME_SOURCE_DIR}"
        VERBATIM
    )
endif()

add_custom_target(lama-runtime-archive DEPENDS "${runtime_archive}")
add_library(lama-runtime-c STATIC IMPORTED)
set_target_properties(lama-runtime-c PROPERTIES
    IMPORTED_LOCATION "${runtime_archive}"
    INTERFACE_INCLUDE_DIRECTORIES "${LAMA_RUNTIME_SOURCE_DIR}"
)
add_dependencies(lama-runtime-c lama-runtime-archive)
