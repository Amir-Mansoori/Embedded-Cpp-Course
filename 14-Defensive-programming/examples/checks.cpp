// Defensive techniques in one file: a project assert with a fault handler,
// validation at a boundary, and a variable stored with an inverted copy.
// Build: g++ -std=c++20 -Wall -Wextra checks.cpp -o checks && ./checks
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <source_location>

// ---- 1. A project-wide assert -------------------------------------------
// On the MCU the handler would record the location in a no-init RAM section,
// put the outputs in a safe state and reset (or halt under the debugger).
[[noreturn]] void fault_handler(const char* expr, std::source_location loc) {
    std::printf("FAULT: '%s' failed at %s:%u\n", expr, loc.file_name(),
                static_cast<unsigned>(loc.line()));
    std::exit(1);   // MCU: safe_state(); NVIC_SystemReset();
}

// Stays enabled in release builds, unlike the standard assert() with NDEBUG.
#define EXPECTS(cond) \
    ((cond) ? static_cast<void>(0) : fault_handler(#cond, std::source_location::current()))

// ---- 2. Validate at the boundary ------------------------------------------
// Data from outside (a UART command, a network packet, a config in Flash) is checked
// once, where it enters, and converted into a type that can only hold valid values.
class DutyCycle {
public:
    static constexpr std::uint8_t kMaxPercent = 95U;    // never drive the motor at 100 %

    // Returns false for out-of-range input instead of clamping silently.
    [[nodiscard]] static bool from_percent(std::uint32_t raw, DutyCycle& out) {
        if (raw > kMaxPercent) {
            return false;
        }
        out = DutyCycle(static_cast<std::uint8_t>(raw));
        return true;
    }
    std::uint8_t percent() const { return percent_; }
    DutyCycle() = default;

private:
    explicit DutyCycle(std::uint8_t p) : percent_(p) {}
    std::uint8_t percent_ = 0U;
};

// Internal code trusts the type, and asserts the invariant only as a bug check.
void set_pwm(DutyCycle d) {
    EXPECTS(d.percent() <= DutyCycle::kMaxPercent);
    std::printf("PWM set to %u %%\n", static_cast<unsigned>(d.percent()));
}

// ---- 3. A critical value stored twice -------------------------------------
// Detects corruption by a stray write, a stack overflow or a bit flip.
class ProtectedU32 {
public:
    explicit ProtectedU32(std::uint32_t v) { set(v); }
    void set(std::uint32_t v) { value_ = v; inverted_ = ~v; }
    [[nodiscard]] bool get(std::uint32_t& out) const {
        if ((value_ ^ inverted_) != 0xFFFFFFFFU) {
            return false;                                 // corrupted: caller goes to a safe state
        }
        out = value_;
        return true;
    }
    void corrupt_for_demo() { value_ ^= 0x10U; }          // simulate a single bit flip
private:
    std::uint32_t value_ = 0U;
    std::uint32_t inverted_ = ~0U;
};

int main() {
    DutyCycle d;
    constexpr std::array<std::uint32_t, 2> kRequests = {50U, 120U};
    for (std::uint32_t request : kRequests) {
        if (DutyCycle::from_percent(request, d)) {
            set_pwm(d);
        } else {
            std::printf("rejected duty cycle %u %%\n", static_cast<unsigned>(request));
        }
    }

    ProtectedU32 speed_limit(3000U);
    std::uint32_t v = 0U;
    std::printf("speed limit read %s\n", speed_limit.get(v) ? "ok" : "CORRUPTED");
    speed_limit.corrupt_for_demo();
    std::printf("speed limit read %s\n", speed_limit.get(v) ? "ok" : "CORRUPTED");

    EXPECTS(v == 3000U);          // passes
    EXPECTS(v == 0U);             // fails: shows the fault handler output
    return 0;
}
