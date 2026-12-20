cmake_minimum_required(VERSION 3.26)
project(simple-lama-virtual-machine LANGUAGES C CXX)

set(CMAKE_CXX_EXTENSIONS OFF)
include(cmake/LamaRuntime.cmake)

include(FetchContent)
FetchContent_Declare(magic_enum
    URL https://codeload.github.com/Neargye/magic_enum/tar.gz/refs/tags/v0.9.8
    URL_HASH SHA256=1e54959a3f3cb675938d858603ad69d0f3f7c82439fc2bf86d7232daec2bd10e
    SYSTEM
)
FetchContent_MakeAvailable(magic_enum)

add_library(lama-binary-io INTERFACE)
target_include_directories(lama-binary-io INTERFACE simple-lama-virtual-machine/binary-io/include)
target_compile_features(lama-binary-io INTERFACE cxx_std_20)

add_library(lama-error INTERFACE)
target_include_directories(lama-error INTERFACE simple-lama-virtual-machine/error/include)
target_compile_features(lama-error INTERFACE cxx_std_20)

add_library(lama-bytecode STATIC
    simple-lama-virtual-machine/bytecode/src/module.cpp
    simple-lama-virtual-machine/bytecode/src/module_table.cpp
    simple-lama-virtual-machine/bytecode/src/program.cpp
)
target_include_directories(lama-bytecode PUBLIC simple-lama-virtual-machine/bytecode/include)
target_link_libraries(lama-bytecode PUBLIC lama-binary-io lama-error)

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
target_link_libraries(lama-vm PUBLIC lama-bytecode lama-runtime magic_enum::magic_enum)

add_executable(simple-lama-virtual-machine simple-lama-virtual-machine/cli/src/main.cpp)
target_link_libraries(simple-lama-virtual-machine PRIVATE lama-vm)

include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
