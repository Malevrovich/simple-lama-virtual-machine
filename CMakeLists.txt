cmake_minimum_required(VERSION 3.26)
project(simple-lama-virtual-machine LANGUAGES C CXX)

set(CMAKE_CXX_EXTENSIONS OFF)
include(cmake/LamaRuntime.cmake)

add_executable(simple-lama-virtual-machine src/main.cpp)
target_compile_features(simple-lama-virtual-machine PRIVATE cxx_std_20)
target_link_libraries(simple-lama-virtual-machine PRIVATE lama-runtime)

include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
