// Polling a hardware status register.
// Compiles on a PC (for reading the assembly); runs only on a microcontroller.
#include <cstdint>

namespace {
constexpr std::uintptr_t kStatusRegAddr = 0x40000010U;  // example address
constexpr std::uint32_t kReadyBit = 1U << 0;
}  // namespace

void wait_until_ready() {
    // volatile: the peripheral changes this register, so every loop
    // iteration must read it again from the bus.
    auto* const status_reg = reinterpret_cast<volatile std::uint32_t*>(kStatusRegAddr);

    while ((*status_reg & kReadyBit) == 0U) {
        // wait until the READY bit is set
    }
}
