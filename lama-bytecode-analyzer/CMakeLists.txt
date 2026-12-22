cmake_minimum_required(VERSION 3.26)
project(lama-bytecode-analyzer LANGUAGES CXX)

if(PROJECT_IS_TOP_LEVEL)
    set(CMAKE_CXX_EXTENSIONS OFF)
    add_subdirectory(../simple-lama-virtual-machine/bytecode bytecode)
endif()

find_package(Boost 1.81 CONFIG REQUIRED)

add_library(lama-bytecode-decoder STATIC
    decoder/include/lama/bytecode.hpp
    decoder/src/bytecode.cpp
)
target_include_directories(lama-bytecode-decoder PUBLIC decoder/include)
target_link_libraries(lama-bytecode-decoder PUBLIC lama-bytecode PRIVATE magic_enum::magic_enum)

add_library(bytecode-analysis STATIC
    analysis/include/analyzer/analysis.hpp
    analysis/src/analysis.cpp
)
target_include_directories(bytecode-analysis PUBLIC analysis/include)
target_compile_features(bytecode-analysis PUBLIC cxx_std_20)
target_link_libraries(bytecode-analysis PUBLIC lama-bytecode-decoder PRIVATE Boost::headers)

add_executable(lama-bytecode-analyzer cli/src/main.cpp)
target_link_libraries(lama-bytecode-analyzer PRIVATE bytecode-analysis lama-bytecode-decoder)

add_executable(generate-benchmark-bytecode EXCLUDE_FROM_ALL benchmark/src/generate.cpp)
target_link_libraries(generate-benchmark-bytecode PRIVATE lama-bytecode)

set_target_properties(lama-bytecode-analyzer generate-benchmark-bytecode
    PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
)
