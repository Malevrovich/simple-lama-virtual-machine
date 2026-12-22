cmake_minimum_required(VERSION 3.26)
project(simple-lama-virtual-machine LANGUAGES C CXX)

set(CMAKE_CXX_EXTENSIONS OFF)
include(cmake/LamaRuntime.cmake)
add_subdirectory(simple-lama-virtual-machine/bytecode bytecode)
add_subdirectory(lama-bytecode-analyzer analyzer)

add_library(lama-program STATIC
    simple-lama-virtual-machine/bytecode/src/module_table.cpp
    simple-lama-virtual-machine/bytecode/src/program.cpp
)
target_link_libraries(lama-program PUBLIC lama-bytecode)

find_package(PkgConfig REQUIRED)
pkg_check_modules(LIBFFI REQUIRED IMPORTED_TARGET libffi)

add_library(lama-runtime STATIC
    simple-lama-virtual-machine/runtime/src/formatted.cpp
    simple-lama-virtual-machine/runtime/src/runtime.cpp
)
target_include_directories(lama-runtime PUBLIC simple-lama-virtual-machine/runtime/include)
target_link_libraries(lama-runtime PUBLIC lama-runtime-c lama-error PRIVATE PkgConfig::LIBFFI)

add_library(lama-vm STATIC
    simple-lama-virtual-machine/vm/src/call_stack.cpp
    simple-lama-virtual-machine/vm/src/vm.cpp
)
target_include_directories(lama-vm PUBLIC simple-lama-virtual-machine/vm/include)
target_link_libraries(lama-vm PUBLIC lama-program lama-runtime)

add_executable(simple-lama-virtual-machine simple-lama-virtual-machine/cli/src/main.cpp)
target_link_libraries(simple-lama-virtual-machine PRIVATE lama-vm)

include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
