// What happens when a function takes a reference: the pop(T& out) walk-through.
// Build: g++ -std=c++17 -Wall -Wextra 02_pass_by_value_or_reference.cpp -o ex02 && ./ex02
#include <cstdint>
#include <cstdio>

namespace {

const std::uint8_t kRxData[] = {0x41, 0x42, 0x43};   // pretend these came from a UART
std::size_t g_next = 0;

// Output through a reference: 'out' is another name for the caller's variable.
bool read_byte(std::uint8_t& out) {
    if (g_next >= sizeof kRxData) {
        return false;
    }
    std::printf("  inside read_byte: &out     = %p\n", static_cast<void*>(&out));
    out = kRxData[g_next++];                 // writes straight into the caller's variable
    return true;
}

// The same with a pointer, as C does it: the caller passes &variable,
// and the function must check for nullptr.
bool read_byte_c_style(std::uint8_t* out) {
    if (out == nullptr || g_next >= sizeof kRxData) {
        return false;
    }
    *out = kRxData[g_next++];
    return true;
}

// The bug: 'out' is a COPY. The result is written into the copy and lost.
bool read_byte_by_value(std::uint8_t out) {
    if (g_next >= sizeof kRxData) {
        return false;
    }
    std::printf("  inside by_value:  &out     = %p (a different object)\n",
                static_cast<void*>(&out));
    out = kRxData[g_next++];
    return true;
}

// Read-only input: const reference for something big, value for something small.
struct Frame {
    std::uint8_t pixels[64 * 64];
};

std::uint32_t sum_pixels(const Frame& frame) {   // no 4 KB copy, cannot modify
    std::uint32_t sum = 0;
    for (std::uint8_t px : frame.pixels) {
        sum += px;
    }
    return sum;
}

}  // namespace

int main() {
    std::uint8_t rec_data = 0;                     // lives on the stack
    std::printf("caller:             &rec_data = %p\n", static_cast<void*>(&rec_data));

    read_byte(rec_data);                           // no '&' at the call site
    std::printf("by reference -> rec_data = 0x%02X\n\n", rec_data);

    read_byte_c_style(&rec_data);                  // explicit '&' at the call site
    std::printf("by pointer   -> rec_data = 0x%02X\n\n", rec_data);

    rec_data = 0;
    g_next = 0;
    read_byte_by_value(rec_data);
    std::printf("by value     -> rec_data = 0x%02X (unchanged: the bug)\n\n", rec_data);

    static Frame frame{};                          // static: 4 KB is too big for a small MCU stack
    frame.pixels[0] = 10;
    frame.pixels[1] = 20;
    std::printf("sum_pixels = %u\n", static_cast<unsigned>(sum_pixels(frame)));
    return 0;
}
