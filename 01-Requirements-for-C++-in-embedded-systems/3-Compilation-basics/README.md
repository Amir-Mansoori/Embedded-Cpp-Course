# Compilation basics for embedded software

What an embedded developer needs to know about the toolchain: the four compilation stages, the flags that matter, `make` and CMake, and what changes when the target is a microcontroller instead of your PC. Two small projects let you try each tool: [make_demo](make_demo) and [cmake_demo](cmake_demo).

## The compilation pipeline

```
Source (.c / .cpp)
   |  preprocessor: #include, #define, #ifdef
Preprocessed source (.i / .ii)
   |  compiler: C++ -> assembly for the target CPU
Assembly (.s)
   |  assembler: assembly -> machine code
Object file (.o)
   |  linker: all .o + libraries + startup code, placed by the linker script
Executable (.elf)  ->  objcopy  ->  .bin / .hex to flash
```

You can stop `g++` after each stage:

| Stage | Command | Output |
| --- | --- | --- |
| Preprocess only | `g++ -E main.cpp -o main.ii` | Source with headers pasted in and macros expanded |
| Compile to assembly | `g++ -S main.cpp -o main.s` | Human-readable assembly |
| Assemble | `g++ -c main.s -o main.o` | Binary object file |
| Link | `g++ main.o utils.o -o app` | Executable |

### Preprocessor
- Replaces every `#include` with the content of the file.
- Expands macros (`#define`).
- Keeps or drops code under `#if`, `#ifdef`, `#ifndef`.
- Removes comments.

The preprocessor knows nothing about C++ types or scopes, which is why C++ replaces most macros with `constexpr`, `inline` functions and templates (chapters 02 and 06).

### Compiler
Translates one preprocessed file (one *translation unit*) into assembly for the target CPU. For `int main() { return 0; }` on x86-64 with `-O0`:

```
main:
    pushq   %rbp
    movq    %rsp, %rbp
    movl    $0, %eax
    popq    %rbp
    ret
```

For a Cortex-M7 (`arm-none-eabi-g++ -mcpu=cortex-m7 -mthumb -O2 -S`) the same function is two Thumb instructions: `movs r0, #0` and `bx lr`. Reading the assembly is the quickest way to check what a C++ feature really costs. [Compiler Explorer](https://godbolt.org) does this in the browser for any compiler and target.

### Assembler
Turns the assembly into machine code inside an object file (`.o`). The object file still has unresolved references: if `main.o` calls `printMessage()`, the call does not have an address yet.

### Linker
Combines the object files into one executable:

- **Symbol resolution.** `main.o` uses `printMessage()`, `utils.o` defines it; the linker connects the two. A missing definition gives `undefined reference`, two definitions give `multiple definition`.
- **Section placement.** Code (`.text`), constants (`.rodata`), initialised data (`.data`) and zero-initialised data (`.bss`) are placed in memory. On a PC the OS loader decides where; on a microcontroller **the linker script** (`.ld`) says exactly which address range is Flash and which is RAM (see [4-System-boot-up](../4-System-boot-up/README.md)).
- **Relocation.** Addresses inside the object files are patched to their final values.
- **Libraries.** Functions you use from the C and C++ libraries (`printf`, `std::cout`, `memcpy`) are pulled in from `libc.a`, `libstdc++.a` and so on. On a microcontroller this is where your binary can suddenly grow by tens of kilobytes.

Try it with the files in [make_demo](make_demo):

```
g++ -c main.cpp      # -> main.o
g++ -c utils.cpp     # -> utils.o
g++ main.o utils.o -o app
```

## GCC flags you will use

`gcc` and `g++` are both front ends of the GNU Compiler Collection. `gcc` compiles a file as C or C++ depending on its extension, but links only the C library; `g++` treats `.c` files as C++ too and links the C++ standard library. Use `gcc` for C, `g++` for C++.

| Flag | Meaning |
| --- | --- |
| `-c` | Compile only, do not link |
| `-o <file>` | Output file name |
| `-I <dir>` | Add a directory to the header search path |
| `-L <dir>` / `-l<lib>` | Library search path / link library `lib<lib>.a` (e.g. `-lm`) |
| `-std=c++17` | Language standard |
| `-O0`, `-Og`, `-O2`, `-Os` | Optimisation: none, debug-friendly, speed, size (`-Os` is common on MCUs) |
| `-g` | Debug information (does not end up in Flash) |
| `-Wall -Wextra -Wpedantic` | Warnings; add `-Werror` in CI so warnings cannot pile up |
| `-Wconversion -Wshadow` | Extra warnings that catch real embedded bugs (silent narrowing, hidden variables) |

### Extra flags for a Cortex-M target

| Flag | Meaning |
| --- | --- |
| `-mcpu=cortex-m7 -mthumb` | Generate Thumb-2 code for this core |
| `-mfpu=fpv5-d16 -mfloat-abi=hard` | Use the hardware FPU and pass floats in FPU registers |
| `-ffunction-sections -fdata-sections` + `-Wl,--gc-sections` | One section per function, so the linker can drop unused code |
| `-fno-exceptions -fno-rtti` | Remove exception and RTTI support (chapters 07 and 11) |
| `-specs=nano.specs` | Link newlib-nano, a smaller C library |
| `-T STM32F767ZITX_FLASH.ld` | Use this linker script |
| `-Wl,-Map=app.map` | Write a map file: where every function and variable ended up and how big it is |

## Looking at what you built

```
arm-none-eabi-size app.elf
   text    data     bss     dec     hex filename
  92312     496   55416  148224   24300 app.elf
```

- **Flash used** = `text` + `data` (the initial values of `.data` are stored in Flash and copied to RAM at start-up).
- **Static RAM used** = `data` + `bss`. The stack and heap come on top.

The `.map` file answers "why is my binary so big?": search it for the largest entries. Other useful tools: `arm-none-eabi-nm --size-sort -C app.elf` (biggest symbols), `arm-none-eabi-objdump -d -C app.elf` (disassembly), `arm-none-eabi-objcopy -O binary app.elf app.bin` (raw image for flashing).

## make

`make` is a build automation tool. Instead of retyping `g++ main.cpp utils.cpp -o app` after each change, you write rules in a file named **`Makefile`** (exact spelling: `make` looks for `GNUmakefile`, `makefile` and `Makefile`, so a file named `MakeFile` is not found on Linux):

```
target: dependencies
	command to build the target      # must start with a TAB, not spaces
```

`make` compares file timestamps and rebuilds only what changed. It is fast and gives full control, but you have to write everything yourself, including header dependencies.

```
cd make_demo
make          # builds app
./app
make clean
```

## CMake

CMake is a **build system generator**: from a `CMakeLists.txt` it generates Makefiles, Ninja files or IDE projects. It is the de facto standard for C++ projects, embedded ones included (STM32CubeIDE and the Zephyr and ESP-IDF SDKs all use it).

Write it the *modern* way: describe **targets** and attach properties to them with `target_include_directories`, `target_compile_options` and `target_compile_features`, instead of setting global variables. Each target then carries its own settings, and a library passes its include paths on to whoever links it.

```
cd cmake_demo
cmake -S . -B build        # configure: generate the build system in ./build
cmake --build build        # build
./build/app
```

The `build` folder is generated; do not commit it (it is in [.gitignore](../../.gitignore)).

### Cross-compiling

The same `CMakeLists.txt` builds for the microcontroller when you give CMake a **toolchain file** that names the cross compiler and the CPU flags, for example [cmake_demo/arm-none-eabi.cmake](cmake_demo/arm-none-eabi.cmake):

```
cmake -S . -B build-arm -DCMAKE_TOOLCHAIN_FILE=arm-none-eabi.cmake
```

A real firmware target also needs the startup file, the linker script (`-T`) and the vendor HAL; chapter 13 builds a complete one. Keeping one `CMakeLists.txt` for both the PC and the MCU is what makes host unit tests possible (chapter 12).

### Why CMake
- One description, many build tools and IDEs.
- Built-in support for cross-compilation through toolchain files.
- Scales to large, modular projects with libraries and tests (`ctest`).
