#pragma once
// Pure logic: no hardware, no globals. The easiest kind of code to test.
#include <array>
#include <cstddef>
#include <cstdint>

template <std::size_t N>
class MovingAverage {
    static_assert(N > 0U, "window must not be empty");

public:
    std::int32_t add(std::int32_t sample) {
        sum_ -= window_[next_];
        window_[next_] = sample;
        sum_ += sample;
        next_ = (next_ + 1U) % N;
        if (count_ < N) {
            ++count_;
        }
        return average();
    }

    std::int32_t average() const {
        return (count_ == 0U) ? 0 : static_cast<std::int32_t>(sum_ / static_cast<std::int64_t>(count_));
    }

private:
    std::array<std::int32_t, N> window_{};
    std::int64_t sum_ = 0;
    std::size_t next_ = 0U;
    std::size_t count_ = 0U;
};
