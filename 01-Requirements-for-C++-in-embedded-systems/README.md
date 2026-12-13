# Chapter 01: Requirements for C++ in embedded systems

Before writing C++ for a microcontroller you need a picture of the machine underneath: how the hardware is reached from code, how source code becomes a binary in Flash, what runs before `main()`, and what kinds of memory there are. The rest of the course builds on these five sections.

| Section | You will learn |
| --- | --- |
| [1. Volatile](1-Volatile/README.md) | Why hardware registers and ISR flags need `volatile`, and why threads need `std::atomic` instead |
| [2. Memory-mapped peripherals](2-Memory-mapped-peripherals/README.md) | How a register address from the reference manual becomes a C++ pointer; blinking an LED without a HAL |
| [3. Compilation basics](3-Compilation-basics/README.md) | Preprocessor, compiler, assembler, linker; GCC flags; `make`, CMake and cross-compiling; reading `size` and the map file |
| [4. System boot-up](4-System-boot-up/README.md) | Vector table, `Reset_Handler`, `.data`/`.bss` initialisation, global constructors, the STM32F767 memory map |
| [5. Memory types](5-Memory-types/README.md) | ROM, Flash, SRAM, DRAM, and which one holds what on an MCU |

## Exercise

1. Cross-compile [gpio_main.cpp](2-Memory-mapped-peripherals/gpio_main.cpp) with `arm-none-eabi-g++ -mcpu=cortex-m7 -mthumb -O2 -S` and find the `str` instruction that writes `BSRR`.
2. Remove `volatile` from `polling_register.cpp`, compile with `-O2 -S`, and explain the difference in the generated loop.
3. Run `arm-none-eabi-size` on any STM32 project and work out how much Flash and static RAM it uses.

> **Applied in the Edge Vision Node**
> The [edge-vision-stm32](https://github.com/Amir-Mansoori/edge-vision-stm32) firmware runs on a Nucleo-F767ZI. Its linker script `firmware/STM32F767ZITX_FLASH.ld` and startup file `firmware/Core/Startup/startup_stm32f767zitx.s` are the ones described in section 4, and `docs/C_baseline_measurements.md` uses `arm-none-eabi-size` (section 3) to measure the C baseline before the move to C++.
