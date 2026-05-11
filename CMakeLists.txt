cmake_minimum_required(VERSION 3.16)
project(TapeSort VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra -Wpedantic)
elseif(MSVC)
    add_compile_options(/W4)
endif()


add_library(tape_lib STATIC
    src/TapeConfig.cpp
    src/FileTape.cpp
    src/TapeSorter.cpp
)

target_include_directories(tape_lib PUBLIC
    ${PROJECT_SOURCE_DIR}/include
)

target_compile_features(tape_lib PUBLIC cxx_std_17)

add_executable(tape_sort
    src/main.cpp
)

target_link_libraries(tape_sort PRIVATE tape_lib)
target_compile_features(tape_sort PRIVATE cxx_std_17)

option(BUILD_TESTS "Build unit tests" ON)

if(BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
