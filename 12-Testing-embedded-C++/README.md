# Chapter 12: Testing embedded C++

Most firmware logic does not need the hardware to be tested: parsers, protocol codecs, filters, state machines, buffers. If the code is structured for it (chapter 10), it can be compiled for the PC and tested in milliseconds, under sanitizers, on every commit. This chapter shows how, and where on-target and hardware-in-the-loop tests take over.

## Why it matters in embedded

Testing on the board is slow (flash, reset, watch a terminal), hard to automate and bad at reaching corner cases: a timer wrap-around after 49 days, a buffer that fills exactly at the end of a frame, a malformed packet. On a PC you can create each of these in one line. Safety standards (IEC 61508, ISO 26262) also require unit tests with documented coverage, which is only practical with host builds.

## 1. The test pyramid for firmware

| Level | Runs on | Tests | Speed | How many |
| --- | --- | --- | --- | --- |
| Unit tests | PC | One class or function, with fakes for its dependencies | milliseconds | many |
| Integration tests | PC (or simulator) | Several modules together, fake hardware at the bottom | seconds | some |
| On-target tests | MCU | Drivers, timing, real peripherals; results over UART or a debugger | minutes | few |
| Hardware-in-the-loop (HIL) | MCU + test rig | The whole device, with simulated sensors, network and faults | minutes to hours | few, automated |

## 2. Make code testable

The single most important decision: **separate logic from hardware.**

- Pure logic (no registers, no HAL, no globals) can be tested directly: [src/moving_average.hpp](examples/src/moving_average.hpp).
- Logic that *uses* hardware takes it as a parameter, so a test can substitute a fake: [src/heartbeat.hpp](examples/src/heartbeat.hpp) blinks an LED using "a clock" and "an LED", both template parameters.

Three ways to substitute a dependency (a *seam*):

| Seam | How | Typical use |
| --- | --- | --- |
| Template parameter | `Heartbeat<FakeLed, FakeClock>` in the test, `Heartbeat<OutputPin<0>, SysTickClock>` on the target | Header-only C++ components; zero run-time cost |
| Interface (virtual) | The class takes an `ILed&`; the test passes a `FakeLed : ILed` | Larger components, stable boundaries (chapter 11) |
| Link time | The test build links `fake_hal.cpp` instead of the vendor HAL | Testing C code or code that calls HAL functions directly |

Keep `#include "stm32f7xx_hal.h"` out of the headers of the logic you want to test, or the test build will not compile.

## 3. Test doubles

| Kind | Does | Example |
| --- | --- | --- |
| Stub | Returns fixed values | A clock that always says 1000 ms |
| Fake | A simple working implementation | A clock whose time the test sets; an in-memory "flash" |
| Spy | Records how it was called | `FakeLed` that stores every `write()` |
| Mock | Is told in advance which calls to expect, fails otherwise | GoogleMock `EXPECT_CALL(led, write(true))` |

Fakes and spies written by hand, like those in [tests/test_heartbeat.cpp](examples/tests/test_heartbeat.cpp), are usually enough and easier to read than mocks.

## 4. A unit test framework

[GoogleTest](https://github.com/google/googletest) is the most common C++ framework; alternatives are Catch2 and doctest, and for C code Unity and CppUTest. A test is a function with assertions:

```cpp
TEST(MovingAverage, AveragesOnlyTheSamplesSeenSoFar) {
    MovingAverage<4> avg;
    avg.add(10);
    EXPECT_EQ(avg.add(20), 15);
}
```

- `EXPECT_*` records a failure and continues; `ASSERT_*` stops the test.
- One behaviour per test, with a name that says what should happen.
- Arrange, act, assert: set up, do one thing, check the result.

### Building and running

The example project fetches GoogleTest with CMake and registers the tests with CTest:

```
cd examples
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

The test executable is built with **AddressSanitizer and UndefinedBehaviorSanitizer** (`-fsanitize=address,undefined`), which catch out-of-bounds accesses, use-after-free and integer overflow that would silently corrupt memory on the MCU. For code shared between threads or with an ISR, use ThreadSanitizer (chapter 09).

### Coverage
Compile with `--coverage` (gcov), run the tests, and generate a report with `gcovr` or `lcov`. Statement and branch coverage show untested paths; safety standards ask for specific coverage levels (up to MC/DC for the highest integrity levels).

## 5. Tests that need the target

Some things can only be checked on the hardware: register configuration, interrupt timing, DMA, real sensor behaviour. Options:
- **On-target unit tests:** the same GoogleTest-style tests (or Unity) compiled for the MCU, reporting over UART or semihosting.
- **Timing measurements:** the Cortex-M DWT cycle counter (`DWT->CYCCNT`) or a GPIO toggled around the code and a logic analyser.
- **HIL:** a test PC drives the device's inputs (UART, Ethernet, CAN, simulated sensors) and checks its outputs, automatically, on every release. Python with `pytest` is a common choice for the PC side.

## 6. Tests in CI

Run the host tests on every push (GitHub Actions, GitLab CI): configure, build with `-Werror`, run `ctest`, publish coverage. A broken test then blocks the merge instead of reaching the board. Chapter 13 sets this up.

## Cost

Tests cost nothing on the target: they are never linked into the firmware. The cost is in design discipline: the seams of section 2. With template seams, the production code is identical to code written without tests in mind.

## Pitfalls

- **Testing through the HAL**: tests that need `stm32f7xx_hal.h` cannot run on a PC. Move the logic out.
- **Different behaviour on PC and MCU**: `int` and `std::size_t` widths, `char` signedness (signed on x86, unsigned on ARM), alignment, endianness. Use fixed-width types and test boundary values.
- **Tests that test the fake**: if a fake grows its own logic, test against behaviour, not against the fake's internals.
- **Sleeping in tests**: inject a clock and advance it instead of waiting for real time.
- **Only testing the happy path**: the value of host tests is in the corner cases: full, empty, wrap-around, malformed input.

## Exercise

1. Add a test that `MovingAverage<1>` always returns the last sample. Then add `MovingAverage<0>` to a test and read the compile error.
2. `Heartbeat` uses `now - last_toggle_ms_` with unsigned arithmetic. Change it to `now >= last_toggle_ms_ + half_period_ms_` and see which test fails, and why.
3. Write a `FakeUart` that collects transmitted bytes, and test a function that formats and sends a status line.
4. Generate a coverage report for the example and find a branch that no test covers.

> **Applied in the Edge Vision Node**
> In [edge-vision-stm32](https://github.com/Amir-Mansoori/edge-vision-stm32) the C++ modules that do not touch hardware (ring buffer, line buffer, command parser, image protocol codec, ICMP checksum) are tested on the PC, first with plain `assert` programs, then with GoogleTest and CTest in a host CMake build that runs in CI. The Python monitor in `tools/monitor/` is the starting point for the HIL tests on the real board.
