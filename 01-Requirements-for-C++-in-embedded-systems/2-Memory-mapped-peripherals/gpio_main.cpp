// Blink LD1 (PB0) on a Nucleo-F767ZI by writing the registers directly.
// Compiles on a PC; runs only on the board (cross-compile, see 3-Compilation-basics).
#include "gpio.h"

namespace {
constexpr std::uint32_t kLedPin = 0U;  // PB0 = LD1 (green)

void delay(std::uint32_t loops) {
    // volatile counter: stops the optimizer from removing the loop.
    // `i = i + 1U;` as a statement instead of `++i`: ++ on a volatile
    // is deprecated since C++20. (A real project uses a hardware timer.)
    volatile std::uint32_t i = 0U;
    while (i < loops) {
        i = i + 1U;
    }
}
}  // namespace

int main() {
    using namespace stm32f767;

    rcc_ahb1enr() |= kGpioBEnBit;                 // 1. enable the GPIOB clock

    GpioRegisters& port = gpiob();
    port.MODER &= ~(3U << (kLedPin * 2U));        // 2. clear the two mode bits
    port.MODER |=  (1U << (kLedPin * 2U));        //    01 = general purpose output

    while (true) {
        port.BSRR = 1U << kLedPin;                // set PB0 (atomic, no read-modify-write)
        delay(1'000'000U);
        port.BSRR = 1U << (kLedPin + 16U);        // reset PB0
        delay(1'000'000U);
    }
}
