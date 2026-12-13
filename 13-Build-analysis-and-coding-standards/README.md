# Chapter 13: Build, analysis and coding standards

Chapter 01 introduced `make` and CMake. This chapter turns them into a professional setup: one CMake project that builds the firmware for the MCU and the tests for the PC, a warning set that catches real embedded bugs, static analysis, a coding standard, and a CI pipeline that runs all of it on every push.

## Why it matters in embedded

In industry, firmware is judged not only by what it does but by how it is built and checked. A reviewer at an automotive or industrial company will ask: does it build from the command line without an IDE? Are warnings errors? Which coding standard, and how is compliance checked? What is the Flash and RAM budget, and who notices when it is exceeded? Answering those with a CI pipeline is part of the job.

## 1. One CMake project, two targets

A typical layout:

```
CMakeLists.txt            top level: options, common settings
cmake/
  arm-none-eabi.cmake     toolchain file (chapter 01)
  warnings.cmake          the warning set below
firmware/                 MCU-only: startup, linker script, vendor HAL, main
  CMakeLists.txt
lib/                      portable C++: drivers' logic, protocols, containers
  CMakeLists.txt
tests/                    host-only: GoogleTest (chapter 12)
  CMakeLists.txt
```

- `lib/` is built as a library for both targets. It must not include vendor headers.
- The top level adds `firmware/` when cross-compiling and `tests/` otherwise:
  ```cmake
  add_subdirectory(lib)
  if(CMAKE_CROSSCOMPILING)
      add_subdirectory(firmware)
  else()
      enable_testing()
      add_subdirectory(tests)
  endif()
  ```
- The firmware target adds the startup file, the linker script and the map file:
  ```cmake
  target_link_options(firmware PRIVATE
      -T${CMAKE_SOURCE_DIR}/firmware/STM32F767ZITX_FLASH.ld
      -Wl,-Map=$<TARGET_FILE_DIR:firmware>/firmware.map
      -Wl,--print-memory-usage)
  ```
- `CMakePresets.json` gives names to the configurations (`host-debug`, `arm-release`) so everyone, and CI, builds the same way: `cmake --preset arm-release`.

The vendor IDE (STM32CubeIDE) can keep its own project for debugging; CMake is the reference build. Recent STM32CubeMX versions can also generate a CMake project directly.

## 2. Warnings

The compiler is the cheapest static analyser you have. [examples/warnings.cmake](examples/warnings.cmake) is a good starting set:

| Warning | Catches |
| --- | --- |
| `-Wall -Wextra -Wpedantic` | The basics, and non-standard extensions |
| `-Wconversion -Wsign-conversion` | Silent narrowing: an `int` sum stored into a `uint8_t`, a negative value into a size |
| `-Wshadow` | A parameter or local hiding a member |
| `-Wold-style-cast` | C casts that may be `reinterpret_cast` in disguise |
| `-Wdouble-promotion` | `float` maths silently done in `double`, which is software-emulated on a single-precision FPU |
| `-Wcast-align` | Pointer casts that create unaligned accesses |
| `-Wnon-virtual-dtor` | Polymorphic class without a virtual destructor |
| `-Werror` | Turns all of the above into build failures |

Apply strict warnings to *your* targets only. Vendor code (HAL, lwIP, FreeRTOS) is compiled with its own flags; mark its include directories as `SYSTEM` so its headers do not trigger your warnings.

## 3. Static analysis

| Tool | What it does | Notes |
| --- | --- | --- |
| **clang-tidy** | Hundreds of checks: bug patterns, C++ Core Guidelines, modernisation, readability, naming | Free; needs `compile_commands.json` (`-DCMAKE_EXPORT_COMPILE_COMMANDS=ON`). Example config: [examples/.clang-tidy](examples/.clang-tidy) |
| **cppcheck** | Data-flow analysis: null dereferences, out-of-bounds, uninitialised variables, leaks | Free; low false-positive rate. Its free MISRA addon covers MISRA **C** 2012 |
| **Sanitizers** | Run-time checks on the PC: ASan, UBSan, TSan | Part of the host test build (chapter 12) |
| Commercial tools (Polyspace, Helix QAC, PC-lint Plus, Parasoft, Coverity, Cppcheck Premium) | Coding-standard compliance (MISRA, AUTOSAR, CERT), formal proofs of absence of run-time errors | Used in safety-certified projects |

Try them on [examples/sample.cpp](examples/sample.cpp):
```
clang-tidy sample.cpp -- -std=c++20
cppcheck --enable=warning,style,performance,portability sample.cpp
```

Introduce analysis on an existing code base gradually: start with a few check groups, fix or explicitly suppress each finding (`// NOLINT(check-name): reason`), then enable more. A suppression without a reason is a finding nobody looked at.

## 4. Coding standards

| Standard | Scope | Where it is used |
| --- | --- | --- |
| **MISRA C++:2023** | C++17; merges the AUTOSAR C++14 guidelines into MISRA | Automotive, industrial, medical, rail. The current reference for safety-related C++ |
| MISRA C:2012 (with amendments) | C | The same industries, for C code (and vendor HALs) |
| AUTOSAR C++14 | C++14 | Older automotive projects; superseded by MISRA C++:2023 |
| SEI CERT C++ | Security-oriented rules | Connected devices, security reviews |
| C++ Core Guidelines | General modern C++ advice | Any project; partly checked by clang-tidy |

Typical topics: no dynamic memory after initialisation, no exceptions or restricted use, no implicit narrowing, explicit casts, every `switch` complete, no recursion, single point of exit or controlled early returns, defined behaviour only. Many rules are the same advice this course gives chapter by chapter.

Compliance is a process, not a tool run: a written list of the rules you apply, a tool that checks the decidable ones, a review for the rest, and a **deviation record** for every justified exception. The functional safety standards (IEC 61508 for industrial systems, ISO 26262 for road vehicles) require such a language subset for safety-related software.

Formatting is a separate, mechanical topic: let **clang-format** decide it with a `.clang-format` file in the repository, so reviews talk about content.

## 5. Continuous integration

[examples/github-actions-ci.yml](examples/github-actions-ci.yml) is a GitHub Actions workflow with two jobs:
1. **host-tests**: configure, build with `-Werror`, run the unit tests, run clang-tidy and cppcheck;
2. **firmware**: install the Arm toolchain, cross-compile, print `arm-none-eabi-size`, and keep the `.elf` and `.map` as build artefacts.

Useful additions:
- a **size budget**: fail the build if Flash or RAM use exceeds a limit, or grows by more than N bytes compared with `main`;
- a coverage report on pull requests;
- on a self-hosted runner connected to a board: flash it and run HIL tests (chapter 12).

## Cost

None of this ends up in the firmware. The cost is set-up time, once, and the discipline of keeping the pipeline green.

## Pitfalls

- **"It builds in my IDE"**: if CI cannot build it from the command line, nobody else can either.
- **Warnings as errors on vendor code**: you end up editing generated files. Separate the targets.
- **Different compiler versions locally and in CI**: pin the toolchain version (or use a container image).
- **Suppressing analysis findings in bulk**: every suppression needs a reason.
- **Treating MISRA as a checklist to pass**: the point is predictable, reviewable code; a deviation with a good reason is fine.

## Exercise

1. Build the chapter 03 examples with [warnings.cmake](examples/warnings.cmake). Fix every warning without casts where possible.
2. Run clang-tidy with the example config on the chapter 04 examples. Which findings do you agree with, and which would you disable for embedded code?
3. Add a CI step that fails when `text + data` of the firmware exceeds 256 KB.
4. Pick five MISRA C++:2023 topics from section 4 and find one place in your own code that would violate each.

> **Applied in the Edge Vision Node**
> In [edge-vision-stm32](https://github.com/Amir-Mansoori/edge-vision-stm32) phase 1 of the roadmap adds a host CMake build with GoogleTest, a cross-compiled CMake firmware build next to the STM32CubeIDE project, GitHub Actions CI with clang-tidy and cppcheck, and a size report compared with the C baseline in `docs/C_baseline_measurements.md`. The project's own C++ follows MISRA C++:2023 where practical, and the planned Modbus core is written in MISRA C.
