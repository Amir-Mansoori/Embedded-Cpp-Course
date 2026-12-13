// RAII: a critical section that cannot be left open.
// On a Cortex-M the two functions would be __get_PRIMASK/__disable_irq/__set_PRIMASK;
// here they are simulated so the example runs on a PC.
// Build: g++ -std=c++17 -Wall -Wextra raii_lock.cpp -o raii_lock && ./raii_lock
#include <cstdint>
#include <cstdio>

namespace fake_cpu {
std::uint32_t primask = 0U;                       // 1 = interrupts disabled
std::uint32_t save_and_disable_irq() { const auto old = primask; primask = 1U; return old; }
void restore_irq(std::uint32_t old) { primask = old; }
}  // namespace fake_cpu

class InterruptLock {
public:
    InterruptLock() : saved_(fake_cpu::save_and_disable_irq()) {}
    ~InterruptLock() { fake_cpu::restore_irq(saved_); }   // runs on EVERY exit path

    InterruptLock(const InterruptLock&) = delete;         // a lock is not copyable
    InterruptLock& operator=(const InterruptLock&) = delete;

private:
    std::uint32_t saved_;    // restores the previous state, so locks can nest
};

namespace {
std::uint32_t g_shared_counter = 0U;              // also written by an ISR

bool add_if_below(std::uint32_t limit) {
    InterruptLock lock;                           // interrupts off from here...
    std::printf("  inside: primask = %u\n", static_cast<unsigned>(fake_cpu::primask));
    if (g_shared_counter >= limit) {
        return false;                             // ...restored here
    }
    ++g_shared_counter;
    return true;                                  // ...and here
}
}  // namespace

int main() {
    add_if_below(1U);
    add_if_below(1U);                             // takes the early return
    std::printf("after:  primask = %u, counter = %u\n",
                static_cast<unsigned>(fake_cpu::primask),
                static_cast<unsigned>(g_shared_counter));
    return 0;
}
