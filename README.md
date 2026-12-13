# Embedded C++ course

A practical course on modern C++ (C++17/20) for microcontrollers and embedded systems. Each chapter explains a group of language features, what they cost on an MCU in Flash, RAM and time, and how they are used in real firmware.

The examples compile and run on a PC, so you can experiment without hardware. Where the target matters, the course uses an **STM32F767 (ARM Cortex-M7)**, as found on the Nucleo-F767ZI board, and the GNU Arm toolchain. Every chapter ends with an **"Applied in the Edge Vision Node"** box linking to [edge-vision-stm32](https://github.com/Amir-Mansoori/edge-vision-stm32), a firmware project that is migrated from C to C++ using exactly these techniques.

## Contents

### Part I: Foundations

| Chapter | Topics |
| --- | --- |
| [01 Requirements for C++ in embedded systems](01-Requirements-for-C++-in-embedded-systems/README.md) | `volatile`, memory-mapped registers, the build pipeline and cross-compiling, boot-up and memory sections, memory types |
| [02 Mixing C and C++](02-Mixing-C-and-C++/README.md) | Linkage, `extern "C"`, name mangling, C++ replacements for C habits, compiler flags and the cost of features |
| [03 Pointers, references and ownership](03-Pointers-references-and-ownership/README.md) | Where objects live, pointers vs references, passing parameters, smart pointers, custom deleters, the heap on an MCU |
| [04 Classes and objects](04-Classes-and-objects/README.md) | Encapsulation, access, member initialisation, `const` and `static` members, operators, friends |
| [05 Object lifetime and RAII](05-Object-lifetime-and-RAII/README.md) | Constructors, destructors, RAII, copy and move, rule of zero/five, objects before `main()` |

### Part II: Generic and safe code

| Chapter | Topics |
| --- | --- |
| [06 Templates and compile-time programming](06-Templates-and-compile-time-programming/README.md) | Function and class templates, non-type parameters, `constexpr`, `static_assert`, `if constexpr`, concepts, code bloat |
| [07 Type-safe interfaces and error handling](07-Type-safe-interfaces-and-error-handling/README.md) | `enum class`, `explicit`, casts, `[[nodiscard]]`, `string_view`, `span`, `optional`, result types, exceptions |
| [08 The standard library on microcontrollers](08-Standard-library-on-microcontrollers/README.md) | What to use and avoid, containers, iterators, lambdas, algorithms, memory pools, `std::pmr` |

### Part III: Hardware and concurrency

| Chapter | Topics |
| --- | --- |
| [09 Interrupts and concurrency](09-Interrupts-and-concurrency/README.md) | ISR rules, `volatile` vs `std::atomic`, memory ordering, critical sections, C callbacks, DMA and caches, RTOS |
| [10 Hardware abstraction](10-Hardware-abstraction/README.md) | Layers, register fields, drivers as classes, wrapping the vendor HAL, namespaces, seams for testing |
| [11 Polymorphism](11-Polymorphism/README.md) | Inheritance, virtual functions and vtables, static polymorphism and CRTP, RTTI |

### Part IV: Quality

| Chapter | Topics |
| --- | --- |
| [12 Testing embedded C++](12-Testing-embedded-C++/README.md) | Host unit tests, test doubles, GoogleTest, sanitizers, coverage, on-target and HIL tests |
| [13 Build, analysis and coding standards](13-Build-analysis-and-coding-standards/README.md) | CMake for host and target, warnings, clang-tidy, cppcheck, MISRA C++:2023, CI |
| [14 Defensive programming](14-Defensive-programming/README.md) | Bugs vs run-time errors, validation, assertions, fault handlers, watchdogs, memory protection |

## How every chapter is organised

1. **Why it matters in embedded**
2. **Concepts**, each with a small example that compiles on a PC
3. **Cost on an MCU**: Flash, RAM and time
4. **Pitfalls**
5. **Exercise**
6. **Applied in the Edge Vision Node**

## Building the examples

You need a C++20 compiler (GCC 11+ or Clang 14+) and CMake 3.16+. On Windows, use WSL.

```
cmake -S . -B build
cmake --build build
./build/03_01_pointer_vs_reference
```

Each example becomes an executable named `<chapter>_<file>`. Every example can also be built on its own; the command is at the top of each file. Chapter 12 has its own CMake project, which downloads GoogleTest:

```
cmake -S 12-Testing-embedded-C++/examples -B build-tests
cmake --build build-tests
ctest --test-dir build-tests --output-on-failure
```

For the target examples you also need the [Arm GNU Toolchain](https://developer.arm.com/downloads/-/arm-gnu-toolchain-downloads) (`arm-none-eabi-g++`), or STM32CubeIDE, which includes it. The examples are built and run on every push by [GitHub Actions](.github/workflows/examples.yml).

## Prerequisites

Good knowledge of C, and basic familiarity with microcontrollers (registers, interrupts, a vendor HAL). No previous C++ is assumed.

## License

See [LICENSE](LICENSE).
