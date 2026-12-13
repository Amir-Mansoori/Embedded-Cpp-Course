# Host unit tests with GoogleTest. Build and run:
#   cmake -S . -B build && cmake --build build && ctest --test-dir build --output-on-failure
cmake_minimum_required(VERSION 3.16)
project(TestingExample LANGUAGES CXX)
enable_testing()

# GoogleTest is downloaded at configure time.
include(FetchContent)
FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG        v1.15.2
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(googletest)

# The code under test: header-only here, exactly the headers the firmware uses.
add_library(app_logic INTERFACE)
target_include_directories(app_logic INTERFACE src)
target_compile_features(app_logic INTERFACE cxx_std_20)

add_executable(unit_tests
    tests/test_moving_average.cpp
    tests/test_heartbeat.cpp
)
target_link_libraries(unit_tests PRIVATE app_logic GTest::gtest_main)
target_compile_options(unit_tests PRIVATE -Wall -Wextra -Wpedantic
                       -fsanitize=address,undefined -fno-omit-frame-pointer)
target_link_options(unit_tests PRIVATE -fsanitize=address,undefined)

include(GoogleTest)
gtest_discover_tests(unit_tests)
