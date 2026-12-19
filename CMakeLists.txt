cmake_minimum_required(VERSION 3.26)
project(simple-lama-virtual-machine LANGUAGES C CXX)

set(CMAKE_CXX_EXTENSIONS OFF)
include(cmake/LamaRuntime.cmake)

add_library(lama-binary-io INTERFACE)
target_include_directories(lama-binary-io INTERFACE simple-lama-virtual-machine/binary-io/include)
target_compile_features(lama-binary-io INTERFACE cxx_std_20)

add_library(lama-error INTERFACE)
target_include_directories(lama-error INTERFACE simple-lama-virtual-machine/error/include)
target_compile_features(lama-error INTERFACE cxx_std_20)

add_library(lama-bytecode STATIC simple-lama-virtual-machine/bytecode/src/module.cpp)
target_include_directories(lama-bytecode PUBLIC simple-lama-virtual-machine/bytecode/include)
target_link_libraries(lama-bytecode PUBLIC lama-binary-io lama-error)

add_executable(simple-lama-virtual-machine simple-lama-virtual-machine/cli/src/main.cpp)
target_link_libraries(simple-lama-virtual-machine PRIVATE lama-bytecode lama-runtime)

include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
