// Sending a command to a peripheral and waiting for its acknowledgement.
// Compiles on a PC (for reading the assembly); runs only on a microcontroller.
#include <cstdint>

namespace {
constexpr std::uintptr_t kControlRegAddr = 0x40001000U;  // example addresses
constexpr std::uintptr_t kStatusRegAddr  = 0x40001004U;
constexpr std::uint32_t kStartCmd = 0x01U;
constexpr std::uint32_t kAckBit   = 1U << 0;
}  // namespace

void send_command_and_wait() {
    auto* const control = reinterpret_cast<volatile std::uint32_t*>(kControlRegAddr);
    auto* const status  = reinterpret_cast<volatile const std::uint32_t*>(kStatusRegAddr);

    *control = kStartCmd;                 // the write itself is the side effect
    while ((*status & kAckBit) == 0U) {   // re-read on every iteration
    }
    // rest of the code
}
