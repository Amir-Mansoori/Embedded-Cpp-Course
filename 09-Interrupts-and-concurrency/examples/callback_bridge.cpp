// Bridging a C callback (as the STM32 HAL uses) to a C++ object.
// Build: g++ -std=c++20 -Wall -Wextra callback_bridge.cpp -o callback_bridge && ./callback_bridge
#include <cstdint>
#include <cstdio>

// ---- What the C HAL looks like (simplified) ---------------------------------
extern "C" {
struct UART_Handle { int instance; };
// The HAL calls this weak C function from the interrupt; the application overrides it.
void HAL_UART_RxCpltCallback(UART_Handle* huart);
}
UART_Handle huart3{3};
void simulate_interrupt() { HAL_UART_RxCpltCallback(&huart3); }   // the "hardware"

// ---- The C++ side ---------------------------------------------------------
class UartReceiver {
public:
    explicit UartReceiver(UART_Handle& handle) : handle_(handle) {}

    bool owns(const UART_Handle* h) const { return h == &handle_; }

    void on_byte_received() {            // called in interrupt context: keep it short
        ++bytes_;
    }

    std::uint32_t bytes() const { return bytes_; }

private:
    UART_Handle& handle_;
    std::uint32_t bytes_ = 0U;           // only the ISR writes it; see chapter 09 before reading it elsewhere
};

namespace {
UartReceiver g_uart3_rx(huart3);         // static storage, trivial constructor (chapter 05)
}

// The bridge: a plain C function with C linkage forwards to the right object.
extern "C" void HAL_UART_RxCpltCallback(UART_Handle* huart) {
    if (g_uart3_rx.owns(huart)) {
        g_uart3_rx.on_byte_received();
    }
}

int main() {
    for (int i = 0; i < 3; ++i) {
        simulate_interrupt();
    }
    std::printf("bytes received: %u\n", static_cast<unsigned>(g_uart3_rx.bytes()));
    return 0;
}
