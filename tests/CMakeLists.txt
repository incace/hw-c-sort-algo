include(FetchContent)

FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG        v1.14.0
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

add_executable(tape_tests
    test_tape.cpp
    test_sorter.cpp
)

target_include_directories(tape_tests PRIVATE
    ${PROJECT_SOURCE_DIR}/include
)

target_link_libraries(tape_tests PRIVATE
    tape_lib
    GTest::gtest_main
)

target_compile_features(tape_tests PRIVATE cxx_std_17)

include(GoogleTest)
gtest_discover_tests(tape_tests)
