# Chapter 14: Defensive programming

Defensive programming is about what the firmware does when something goes wrong: invalid input, a bug that slipped through testing, a corrupted variable, a stack overflow, a peripheral that stops responding. The goal is not to never fail, which is impossible, but to **detect** failures early and **react** predictably, ideally by reaching a safe state.

## Why it matters in embedded

A desktop program that crashes shows a dialog. A motor controller that crashes may keep driving the motor. Embedded devices run unattended for years, in electrically noisy environments, with no one to restart them. Functional safety standards (IEC 61508, ISO 26262) make this explicit: you must show how faults are detected and how the system reacts, within a bounded time.

## 1. Bugs vs run-time conditions

The first decision for every check: is a failure a **bug** or an **expected situation**?

| | Expected run-time condition | Bug (broken invariant) |
| --- | --- | --- |
| Examples | Malformed packet, full buffer, sensor timeout, out-of-range command | Null pointer where none is possible, index past the end, impossible state |
| Handled with | Return values: `bool`, `enum class`, `std::optional`, result types (chapter 07) | Assertions and a fault handler |
| Reaction | Reject, retry, report, degrade | Stop, go to a safe state, record, reset |

Mixing them up gives either code that silently continues with corrupted data or code that resets on every malformed packet.

## 2. Compile-time checks first

Whatever the compiler can check costs nothing at run time and cannot fail in the field:
- `static_assert` for sizes, layouts, clock and timer calculations (chapter 06);
- types that cannot hold invalid values: `enum class`, strong types, `std::span` instead of pointer and length (chapter 07);
- `[[nodiscard]]` so errors cannot be ignored;
- warnings as errors and static analysis (chapter 13).

## 3. Validate at the boundary

Check data **once, where it enters** the system (UART, network, CAN, Flash configuration, sensor values) and convert it into a type that only holds valid values. Code behind the boundary can then rely on the type:

```cpp
[[nodiscard]] static bool DutyCycle::from_percent(std::uint32_t raw, DutyCycle& out);  // checks 0..95
void set_pwm(DutyCycle d);                                                              // cannot receive 120 %
```

Reject invalid input rather than silently clamping it, unless clamping is the documented behaviour, and count rejections so they show up in diagnostics. See [examples/checks.cpp](examples/checks.cpp).

## 4. Assertions

The standard `assert()` disappears when `NDEBUG` is defined, which is usually the case in release builds. That is the build that runs in the field, so firmware projects define their own assertion that stays enabled and calls a fault handler:

```cpp
[[noreturn]] void fault_handler(const char* expr, std::source_location loc);

#define EXPECTS(cond) \
    ((cond) ? static_cast<void>(0) : fault_handler(#cond, std::source_location::current()))
```

On the MCU the fault handler:
1. puts outputs into a **safe state** (motor off, valves closed, outputs to a defined level);
2. records the location (file, line, program counter) in a RAM section that is not cleared at reset (`.noinit`), or in Flash;
3. halts if a debugger is attached (`__BKPT`), otherwise resets (`NVIC_SystemReset()`);
4. after the reset, the firmware reads the record and the reset cause and reports them.

Use assertions for **preconditions** (what a function requires from its caller), **postconditions** (what it guarantees) and **invariants** (what is always true for an object). C++26 adds language-level contracts (`pre`, `post`, `contract_assert`) for the same purpose.

## 5. Hardware fault handlers

A Cortex-M raises a fault on invalid memory accesses, undefined instructions, division by zero (if enabled) and unaligned accesses (if enabled). The default handlers in the startup file are infinite loops. Replace them with a handler that:
- reads the fault status registers (`SCB->CFSR`, `HFSR`, `MMFAR`, `BFAR`) and the stacked program counter;
- stores them like the assertion record above;
- goes to a safe state and resets.

Enable the separate `MemManage`, `BusFault` and `UsageFault` handlers (`SCB->SHCSR`) so faults are not all reported as `HardFault`, and enable traps for division by zero (`SCB->CCR`).

## 6. Watchdogs

A watchdog resets the MCU when the firmware stops refreshing it in time. It catches what nothing else does: endless loops, deadlocks, a hung peripheral wait.
- Refresh it in **one** place, after checking that all the important activities have run (each task or loop stage sets a flag; the refresher checks all flags, then refreshes and clears them). Refreshing from a timer interrupt only proves that the timer interrupt works.
- A **window watchdog** (STM32 `WWDG`) also resets when refreshed *too early*, catching code that runs too fast or in a tight loop around the refresh.
- The independent watchdog (`IWDG`) runs from its own clock and keeps working if the main clock fails.
- After a watchdog reset, read the reset cause (`RCC->CSR` on STM32) and log it.

## 7. Memory protection and corruption detection

| Threat | Detection |
| --- | --- |
| Stack overflow | Fill the stack with a pattern at start-up and check the high-water mark; an MPU guard region below the stack; RTOS stack checking |
| Stray writes | MPU regions (read-only code, no-execute RAM, no access to unused space) |
| Corrupted critical variables | Store them twice, the second copy inverted, and compare on every read (`ProtectedU32` in the example) |
| Corrupted Flash or configuration | CRC over the image at boot (`CRC` peripheral), CRC over each configuration block |
| RAM errors | Run-time RAM tests (March tests) in safety-certified products; ECC RAM on newer MCUs |

Remember chapter 03: avoiding the heap after start-up removes a whole class of failures (fragmentation, exhausted heap) that would otherwise need its own detection.

## 8. Exceptions and defensive C++

With exceptions disabled (the common case on MCUs, chapter 07), the defensive tools are return values, assertions and fault handlers. Where exceptions are enabled (embedded Linux), the same split applies: exceptions for run-time conditions that the immediate caller cannot handle, assertions for bugs, `noexcept` on functions that must not fail (destructors, move operations, interrupt-safe code).

RAII (chapter 05) is a defensive technique too: a resource released in a destructor cannot be forgotten on an error path.

## Cost on an MCU

| Technique | Cost |
| --- | --- |
| `static_assert`, strong types, `[[nodiscard]]` | None |
| Boundary validation | A few comparisons per input |
| Enabled assertions | A compare and branch each; the strings for file names (use `__FILE_NAME__` or numeric IDs to save Flash) |
| Inverted copies | Double RAM for those variables, an XOR per read |
| CRC of the image at boot | Start-up time, proportional to Flash size |
| Watchdog | A refresh per loop |

## Pitfalls

- **`assert` compiled out in release**: the checks you relied on are gone where they matter.
- **Resetting without recording why**: an intermittent field failure becomes impossible to diagnose.
- **Refreshing the watchdog in an interrupt** or in a loop that waits for a peripheral.
- **Fault handlers that do too much**: the system is already in an unknown state. Keep them short and independent of the code that may have failed (no heap, no HAL calls that might fault again).
- **Silently clamping invalid input**: hides a broken sender.
- **Defending against the impossible everywhere**: checks scattered through internal code hide the real logic. Validate at the boundary, assert invariants, and trust the types in between.

## Exercise

1. Run [examples/checks.cpp](examples/checks.cpp). Change `EXPECTS` so that, in a test build, it throws or records instead of exiting, and write a GoogleTest that checks `set_pwm` rejects an invalid value (chapter 12).
2. Write a `HardFault_Handler` for the STM32F767 that saves `CFSR`, `HFSR`, `BFAR` and the stacked PC into a `.noinit` struct, and prints them after the next reset.
3. Implement stack painting: fill the unused stack with `0xDEADBEEF` before `main()`, and write a function that returns the maximum stack depth used so far.
4. Design the watchdog refresh for a main loop with three stages (UART, network, image processing) so that a hang in any one stage causes a reset.

> **Applied in the Edge Vision Node**
> In [edge-vision-stm32](https://github.com/Amir-Mansoori/edge-vision-stm32) commands arriving over UART and image packets arriving over UDP are validated at the boundary, and the C version's missing overflow check in the line buffer is one of the first fixes in the C++ migration. Phase 3 of the roadmap (real-time and robustness) adds a fault handler with a reset record, the independent watchdog, stack high-water monitoring and CRC checks on the image protocol.
