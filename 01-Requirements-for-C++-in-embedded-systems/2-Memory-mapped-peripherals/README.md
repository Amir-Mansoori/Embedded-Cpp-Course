# Memory-mapped peripherals

On ARM Cortex-M (and AVR, RISC-V and most other MCUs) peripherals such as GPIO, UART and timers are not reached through special I/O instructions. Their registers are **mapped into the normal address space**: reading or writing a fixed address reads or writes the hardware register. In C and C++ you do this through a pointer.

![Example of memory mapping](../../Images/Memory_mapped.png)

## From the reference manual to code

The numbers come from the microcontroller's reference manual. For the STM32F767 (RM0410):

| What | Address / offset | Where in RM0410 |
| --- | --- | --- |
| RCC base | `0x4002 3800` | Memory map, table 1 |
| `RCC_AHB1ENR` (clock enable for GPIO ports) | base + `0x30` | RCC register map |
| GPIOB base | `0x4002 0400` | Memory map, table 1 |
| GPIO registers `MODER` ... `AFR[1]` | base + `0x00` ... `0x24` | GPIO register map |

[gpio.h](gpio.h) describes the register block as a `struct` whose members are laid out exactly like the hardware, and [gpio_main.cpp](gpio_main.cpp) blinks LD1 (green, PB0) on a Nucleo-F767ZI.

## Points that matter in C++

- **`reinterpret_cast`, not a C cast.** `reinterpret_cast<GpioRegisters*>(addr)` says explicitly "I am turning an integer into a pointer". It is easy to search for and review. A C-style cast hides it.
- **`constexpr` addresses, not `#define`.** An address is a typed constant with a scope. Note that the *pointer* cannot be `constexpr` (a `reinterpret_cast` is not allowed in a constant expression), so the code uses a small inline function that returns a reference.
- **Every register member is `volatile`** (see [1-Volatile](../1-Volatile/README.md)).
- **Use `BSRR` to set or clear a pin.** `ODR |= mask` is a read-modify-write: if an interrupt changes another pin of the same port between the read and the write, that change is lost. A write to `BSRR` sets (bits 0..15) or resets (bits 16..31) pins in one atomic bus write.
- **Unsigned literals for bit masks.** `3U << (pin * 2U)` instead of `0b11 << (5 * 2)`: shifting a signed `int` into bit 31 is undefined behaviour before C++20, and MISRA requires unsigned operands for bitwise operators.
- **Enable the peripheral clock first.** On STM32 a GPIO port does nothing until its clock is enabled in `RCC_AHB1ENR`. Forgetting this is the most common "my LED does not blink" bug.
- **`static_assert` the layout.** If someone adds a member to the struct, the build fails instead of the firmware silently writing to the wrong register.

In a real project you would use the vendor's CMSIS header (`stm32f767xx.h`), which already defines these structs. Writing one by hand once is the best way to understand what that header does. Chapter 10 builds a type-safe driver on top of it.
