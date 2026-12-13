// Handing data from a producer (an ISR on the MCU, a thread here) to a consumer
// with one atomic flag and acquire/release ordering.
//
// Build: g++ -std=c++20 -Wall -Wextra -pthread mailbox_acquire_release.cpp -o mailbox && ./mailbox
// Check: add -fsanitize=thread. Then change the release/acquire to relaxed
//        and see ThreadSanitizer report the race on 'data_'.
#include <array>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <thread>

// One slot: the producer may only write when it is empty, the consumer may only
// read when it is full. The flag both signals and orders the data accesses.
class Mailbox {
public:
    // Producer side (ISR).
    bool try_put(const std::array<std::uint16_t, 4>& sample) {
        if (full_.load(std::memory_order_acquire)) {
            return false;                                  // consumer has not taken the last one
        }
        data_ = sample;                                    // 1. write the payload...
        full_.store(true, std::memory_order_release);      // 2. ...then publish it
        return true;
    }

    // Consumer side (main loop).
    bool try_take(std::array<std::uint16_t, 4>& out) {
        if (!full_.load(std::memory_order_acquire)) {      // 3. see the flag...
            return false;
        }
        out = data_;                                       // 4. ...then the payload is complete
        full_.store(false, std::memory_order_release);     // 5. give the slot back
        return true;
    }

    static_assert(std::atomic<bool>::is_always_lock_free, "an ISR must never wait for a lock");

private:
    std::array<std::uint16_t, 4> data_{};                  // plain data, protected by the protocol
    std::atomic<bool> full_{false};
};

int main() {
    Mailbox box;
    constexpr std::uint16_t kCount = 10000U;

    std::thread producer([&box] {
        for (std::uint16_t i = 0U; i < kCount;) {
            const std::uint16_t v = i;
            if (box.try_put({v, v, v, v})) {
                ++i;
            }
        }
    });

    std::uint32_t received = 0U;
    std::uint32_t torn = 0U;
    std::array<std::uint16_t, 4> s{};
    while (received < kCount) {
        if (box.try_take(s)) {
            if (s[0] != s[3]) {
                ++torn;                                    // never happens with acquire/release
            }
            ++received;
        }
    }
    producer.join();
    std::printf("received %u samples, %u torn\n", static_cast<unsigned>(received),
                static_cast<unsigned>(torn));
    return 0;
}
