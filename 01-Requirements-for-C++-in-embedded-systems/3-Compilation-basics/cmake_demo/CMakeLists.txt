cmake_minimum_required(VERSION 3.16)
project(MyEmbeddedApp LANGUAGES CXX)

# Modern CMake: everything is attached to a target with target_*(),
# instead of global variables such as CMAKE_CXX_FLAGS or include_directories().
add_executable(app
    src/main.cpp
    src/utils.cpp
)

target_include_directories(app PRIVATE src)
target_compile_features(app PRIVATE cxx_std_17)
set_target_properties(app PROPERTIES CXX_EXTENSIONS OFF)
target_compile_options(app PRIVATE -Wall -Wextra -Wpedantic)
