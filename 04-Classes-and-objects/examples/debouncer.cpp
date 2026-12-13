// A class with an invariant: a push-button debouncer.
// Build: g++ -std=c++17 -Wall -Wextra debouncer.cpp -o debouncer && ./debouncer
#include <cstdint>
#include <cstdio>

class Debouncer {
public:
    // explicit: no accidental conversion from an integer to a Debouncer
    explicit Debouncer(std::uint8_t stable_samples) : required_(stable_samples) {}

    // Feed one raw sample (e.g. every 1 ms from a timer). Returns true when
    // the debounced state changed.
    bool update(bool raw) {
        if (raw == state_) {
            count_ = 0U;
            return false;
        }
        if (++count_ < required_) {
            return false;
        }
        state_ = raw;
        count_ = 0U;
        ++changes_;
        return true;
    }

    bool pressed() const { return state_; }          // const: does not modify the object
    std::uint32_t changes() const { return changes_; }

    static constexpr std::uint8_t kDefaultSamples = 5U;   // shared by all objects

private:
    // Default member initialisers: every object starts in a valid state.
    const std::uint8_t required_;
    std::uint8_t count_ = 0U;
    bool state_ = false;
    std::uint32_t changes_ = 0U;
};

int main() {
    Debouncer button(Debouncer::kDefaultSamples);
    // A noisy press: bounces, then stable high, then stable low.
    const bool samples[] = {1, 0, 1, 0, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0};
    for (bool s : samples) {
        if (button.update(s)) {
            std::printf("state -> %s\n", button.pressed() ? "pressed" : "released");
        }
    }
    std::printf("changes = %u, sizeof(Debouncer) = %zu bytes\n",
                static_cast<unsigned>(button.changes()), sizeof(Debouncer));
    return 0;
}
