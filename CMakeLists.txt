# Builds every example of the course on the PC.
#   cmake -S . -B build && cmake --build build
#   ./build/03_01_pointer_vs_reference      (one executable per example)
#
# Chapter 12 has its own project with GoogleTest: see 12-Testing-embedded-C++/examples.
cmake_minimum_required(VERSION 3.16)
project(EmbeddedCppCourse LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
find_package(Threads REQUIRED)

set(COURSE_WARNINGS -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
option(COURSE_WERROR "Treat warnings as errors" ON)
if(COURSE_WERROR)
    list(APPEND COURSE_WARNINGS -Werror)
endif()

# One executable per .cpp file in a chapter's examples/ folder, named <chapter>_<file>.
function(add_chapter_examples chapter_dir)
    string(SUBSTRING "${chapter_dir}" 0 2 chapter_number)
    file(GLOB sources CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/${chapter_dir}/examples/*.cpp")
    foreach(src IN LISTS sources)
        get_filename_component(name "${src}" NAME_WE)
        set(target "${chapter_number}_${name}")
        add_executable(${target} "${src}")
        target_compile_options(${target} PRIVATE ${COURSE_WARNINGS})
        target_link_libraries(${target} PRIVATE Threads::Threads)
    endforeach()
endfunction()

# --- Chapter 01: these files dereference MCU addresses, so they are compiled but not linked.
set(CH01 "01-Requirements-for-C++-in-embedded-systems")
add_library(01_mcu_only OBJECT
    ${CH01}/1-Volatile/interrupt_flag.cpp
    ${CH01}/1-Volatile/polling_register.cpp
    ${CH01}/1-Volatile/wait_for_ack.cpp
    ${CH01}/2-Memory-mapped-peripherals/gpio_main.cpp
)
target_compile_options(01_mcu_only PRIVATE ${COURSE_WARNINGS})
add_executable(01_thread_flag ${CH01}/1-Volatile/thread_flag.cpp)
target_compile_options(01_thread_flag PRIVATE ${COURSE_WARNINGS})
target_link_libraries(01_thread_flag PRIVATE Threads::Threads)

# --- Chapter 02: C and C++ linked together.
set(CH02 "02-Mixing-C-and-C++/examples")
add_executable(02_mix ${CH02}/main.c ${CH02}/legacy_driver.c ${CH02}/app.cpp)
set_source_files_properties(${CH02}/main.c ${CH02}/legacy_driver.c PROPERTIES COMPILE_OPTIONS "-std=c11")
target_compile_options(02_mix PRIVATE -Wall -Wextra -Wpedantic $<$<BOOL:${COURSE_WERROR}>:-Werror>)

# --- Chapters 03 to 11, 13, 14: one executable per example.
foreach(chapter IN ITEMS
        03-Pointers-references-and-ownership
        04-Classes-and-objects
        05-Object-lifetime-and-RAII
        06-Templates-and-compile-time-programming
        07-Type-safe-interfaces-and-error-handling
        08-Standard-library-on-microcontrollers
        09-Interrupts-and-concurrency
        10-Hardware-abstraction
        11-Polymorphism
        13-Build-analysis-and-coding-standards
        14-Defensive-programming)
    add_chapter_examples(${chapter})
endforeach()
