include(FetchContent)
FetchContent_Declare(magic_enum
    URL https://codeload.github.com/Neargye/magic_enum/tar.gz/refs/tags/v0.9.8
    URL_HASH SHA256=1e54959a3f3cb675938d858603ad69d0f3f7c82439fc2bf86d7232daec2bd10e
    SYSTEM
)
FetchContent_MakeAvailable(magic_enum)

add_library(lama-binary-io INTERFACE)
target_include_directories(lama-binary-io INTERFACE ../binary-io/include)
target_compile_features(lama-binary-io INTERFACE cxx_std_20)

add_library(lama-error INTERFACE)
target_include_directories(lama-error INTERFACE ../error/include)
target_compile_features(lama-error INTERFACE cxx_std_20)

add_library(lama-bytecode STATIC
    include/lama/bytecode_reader.hpp
    include/lama/capture.hpp
    include/lama/instruction_set.hpp
    include/lama/module.hpp
    include/lama/opcode.hpp
    include/lama/targets.hpp
    src/module.cpp
)
target_include_directories(lama-bytecode PUBLIC include)
target_link_libraries(lama-bytecode PUBLIC lama-binary-io lama-error magic_enum::magic_enum)
