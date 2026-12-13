// Type-safe register fields and a GPIO driver that runs against fake registers on a PC.
// Build: g++ -std=c++20 -Wall -Wextra register_field.cpp -o register_field && ./register_field
#include <cstdint>
#include <cstdio>

// ---- Layer 1: register access helpers -------------------------------------
// A field is described at compile time by its offset and width; read/modify/write
// code is generated with constant masks.
template <unsigned Offset, unsigned Width>
struct Field {
    static_assert(Width > 0U && Offset + Width <= 32U, "field must fit in a 32-bit register");
    static constexpr std::uint32_t kMask = ((Width == 32U) ? 0xFFFFFFFFU : ((1U << Width) - 1U)) << Offset;

    static constexpr std::uint32_t read(std::uint32_t reg) { return (reg & kMask) >> Offset; }

    static void write(volatile std::uint32_t& reg, std::uint32_t value) {
        const std::uint32_t old = reg;                       // one read...
        reg = (old & ~kMask) | ((value << Offset) & kMask);  // ...one write
    }
};

// ---- Layer 2: register block (layout from the reference manual) -----------
struct GpioRegisters {
    volatile std::uint32_t MODER, OTYPER, OSPEEDR, PUPDR, IDR, ODR, BSRR, LCKR;
    volatile std::uint32_t AFR[2];
};

enum class PinMode : std::uint32_t { Input = 0U, Output = 1U, Alternate = 2U, Analog = 3U };

// ---- Layer 3: driver ------------------------------------------------------
// The pin number is a template parameter: every mask is a constant, and an invalid
// pin does not compile. The register block is passed in, so the same driver runs
// on the target (real address) and in a unit test (a plain struct in RAM).
template <unsigned Pin>
class OutputPin {
    static_assert(Pin < 16U, "a GPIO port has 16 pins");
    using ModeField = Field<Pin * 2U, 2U>;

public:
    explicit OutputPin(GpioRegisters& port) : port_(port) {
        ModeField::write(port_.MODER, static_cast<std::uint32_t>(PinMode::Output));
    }
    void set() { port_.BSRR = 1U << Pin; }
    void clear() { port_.BSRR = 1U << (Pin + 16U); }
    void write(bool on) { on ? set() : clear(); }

private:
    GpioRegisters& port_;
};

// ---- Layer 4: application -------------------------------------------------
// Knows "status LED", not "PB0" or "BSRR".
template <typename Led>
void show_error(Led& led, bool error) { led.write(error); }

int main() {
    GpioRegisters fake_port{};          // on the target: *reinterpret_cast<GpioRegisters*>(0x40020400U)
    OutputPin<7> led(fake_port);
    show_error(led, true);

    std::printf("MODER = 0x%08X (pin 7 mode = %u)\n", static_cast<unsigned>(fake_port.MODER),
                static_cast<unsigned>(Field<14U, 2U>::read(fake_port.MODER)));
    std::printf("BSRR  = 0x%08X (last write: set pin 7)\n", static_cast<unsigned>(fake_port.BSRR));
    return 0;
}
