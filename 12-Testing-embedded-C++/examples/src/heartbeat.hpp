#pragma once
// Logic that depends on hardware (an LED and a clock), written against template
// parameters so a test can pass fakes. On the target: Heartbeat<OutputPin<0>, SysTickClock>.
#include <cstdint>

template <typename Led, typename Clock>
class Heartbeat {
public:
    Heartbeat(Led& led, const Clock& clock, std::uint32_t period_ms)
        : led_(led), clock_(clock), half_period_ms_(period_ms / 2U), last_toggle_ms_(clock.now_ms()) {}

    // Call often from the main loop.
    void poll() {
        const std::uint32_t now = clock_.now_ms();
        if (now - last_toggle_ms_ >= half_period_ms_) {   // unsigned subtraction: wrap-around safe
            on_ = !on_;
            led_.write(on_);
            last_toggle_ms_ = now;
        }
    }

private:
    Led& led_;
    const Clock& clock_;
    std::uint32_t half_period_ms_;
    std::uint32_t last_toggle_ms_;
    bool on_ = false;
};
