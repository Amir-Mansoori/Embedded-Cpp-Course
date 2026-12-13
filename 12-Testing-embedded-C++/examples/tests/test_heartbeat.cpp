#include <gtest/gtest.h>

#include <cstdint>
#include <vector>

#include "heartbeat.hpp"

namespace {
// Test doubles: simple classes with the same interface as the real drivers.
struct FakeLed {
    std::vector<bool> writes;            // the heap is fine in a PC test
    void write(bool on) { writes.push_back(on); }
};

struct FakeClock {
    std::uint32_t ms = 0U;
    std::uint32_t now_ms() const { return ms; }
};
}  // namespace

TEST(Heartbeat, DoesNothingBeforeHalfAPeriod) {
    FakeLed led;
    FakeClock clock;
    Heartbeat hb(led, clock, 1000U);
    clock.ms = 499U;
    hb.poll();
    EXPECT_TRUE(led.writes.empty());
}

TEST(Heartbeat, TogglesEveryHalfPeriod) {
    FakeLed led;
    FakeClock clock;
    Heartbeat hb(led, clock, 1000U);
    for (std::uint32_t t = 0U; t <= 1500U; t += 10U) {
        clock.ms = t;
        hb.poll();
    }
    EXPECT_EQ(led.writes, (std::vector<bool>{true, false, true}));
}

TEST(Heartbeat, SurvivesTimerWrapAround) {
    FakeLed led;
    FakeClock clock;
    clock.ms = 0xFFFFFF00U;                // 256 ms before the 32-bit counter wraps
    Heartbeat hb(led, clock, 1000U);
    clock.ms = 0x000001F4U;                // 756 ms later, after the wrap
    hb.poll();
    EXPECT_EQ(led.writes.size(), 1U);
}
