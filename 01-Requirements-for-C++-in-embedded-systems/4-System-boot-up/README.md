# System boot-up

What happens between power-on and the first line of `main()`, and why it matters for C++. The example is the STM32F767 (Cortex-M7) with the startup file and linker script that STM32CubeIDE generates.

## From reset to `main()`

1. **The core reads the vector table.** A Cortex-M does not start by executing an instruction at a fixed address. It reads two 32-bit words from the start of the vector table:
   - word 0: the initial value of the **stack pointer** (`_estack`, the top of RAM);
   - word 1: the address of **`Reset_Handler`**.

   On the STM32F7 the boot address comes from the `BOOT0` pin and the `BOOT_ADD0`/`BOOT_ADD1` option bytes. With `BOOT0` low and default option bytes the core boots from Flash (reached through the ITCM bus at `0x0020 0000`; the same Flash is also visible on the AXI bus at `0x0800 0000`, which is where the linker script places the program).

2. **`Reset_Handler` runs** (in `startup_stm32f767zitx.s`, assembly):

   ```
   Reset_Handler:
     ldr   sp, =_estack        ; set the stack pointer
     bl    SystemInit          ; FPU access, vector table offset (VTOR)
     ; copy .data from Flash (_sidata) to RAM (_sdata .. _edata)
     ; fill .bss (_sbss .. _ebss) with zeros
     bl    __libc_init_array   ; run C++ constructors of global/static objects
     bl    main
   ```

3. **`main()` runs.** In a CubeMX project `main()` then calls `HAL_Init()` and `SystemClock_Config()`, which set up the PLL. Until then the core runs from the 16 MHz internal oscillator.

### `SystemInit()`
Provided by CMSIS in `system_stm32f7xx.c`. On the F7 it:
- enables full access to the FPU (CP10/CP11), so floating-point code does not fault;
- sets `SCB->VTOR` if the vector table is relocated (for example for a bootloader).

Clock and PLL configuration are **not** done here in CubeMX projects; they happen later in `SystemClock_Config()`.

## What this means for C++

- **Global constructors run before `main()`,** called from `__libc_init_array`. At that moment the clocks still run at 16 MHz and no peripheral is initialised. A global object whose constructor touches a UART or calls `HAL_Delay()` will misbehave. Keep constructors of global objects trivial (or `constexpr`) and add an explicit `init()` called from `main()`.
- **The order of constructors across files is unspecified** (the *static initialisation order fiasco*). A global in `a.cpp` must not depend on a global in `b.cpp` during construction.
- **Global destructors never run,** because `main()` never returns on a microcontroller. Projects often compile with `-fno-use-cxa-atexit` so destructors are not even registered.
- **`.data` and `.bss` cost start-up time.** A large global array with non-zero initial values is copied byte by byte at every reset, and also takes Flash for its initial values. `constexpr` / `const` data can stay in Flash (`.rodata`) and costs no RAM at all.

## Memory sections

| Section | Contents | Lives in | Initialised by |
| --- | --- | --- | --- |
| `.isr_vector` | Vector table | Flash | linker |
| `.text` | Code | Flash | linker |
| `.rodata` | `const` / `constexpr` data, string literals | Flash | linker |
| `.data` | Globals/statics with a non-zero initial value | RAM (initial values in Flash) | `Reset_Handler` copy loop |
| `.bss` | Globals/statics without initial value or `= 0` | RAM | `Reset_Handler` zero loop |
| heap | `malloc` / `new` | RAM, after `.bss` | grows up |
| stack | Local variables, return addresses, saved registers | RAM, from `_estack` down | grows down |

They are defined in the linker script, for example `STM32F767ZITX_FLASH.ld`:

```
_estack = ORIGIN(RAM) + LENGTH(RAM);   /* top of RAM */
_Min_Heap_Size  = 0x200;               /* 512 B: link fails if not available */
_Min_Stack_Size = 0x400;               /* 1 KB */

MEMORY
{
  RAM   (xrw) : ORIGIN = 0x20000000, LENGTH = 512K
  FLASH (rx)  : ORIGIN = 0x8000000,  LENGTH = 2048K
}
```

Note that `_Min_Stack_Size` is only a check at link time. Nothing stops the stack from growing into `.bss` at run time; chapter 14 shows how to detect it.

<p align="center">
  <img src="../../Images/memory.png" alt="Figure 1: Memory sections" />
</p>

## STM32F767 memory map

| Region | Address | Size | Notes |
| --- | --- | --- | --- |
| ITCM RAM | `0x0000 0000` | 16 KB | Zero wait state, instruction bus. For time-critical code (ISRs) |
| Flash (ITCM interface) | `0x0020 0000` | 2 MB | Boot alias, with the ART accelerator |
| Flash (AXI interface) | `0x0800 0000` | 2 MB | Where the linker script places the program |
| DTCM RAM | `0x2000 0000` | 128 KB | Zero wait state, not cached, not reachable by every DMA |
| SRAM1 | `0x2002 0000` | 368 KB | General RAM, reachable by DMA and Ethernet |
| SRAM2 | `0x2007 C000` | 16 KB | General RAM |
| Peripherals | `0x4000 0000` | | APB1, APB2, AHB1 (GPIO at `0x4002 0000`), AHB2 |

DTCM, SRAM1 and SRAM2 are contiguous, so the default linker script treats them as one 512 KB `RAM` region. When you need DMA buffers or cache control, you split it (see chapter 09 for the data cache).
