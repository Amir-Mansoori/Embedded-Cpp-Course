// std::array, iterators, lambdas and algorithms: all heap-free.
// Build: g++ -std=c++20 -Wall -Wextra algorithms.cpp -o algorithms && ./algorithms
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <numeric>

int main() {
    std::array<std::int16_t, 8> samples = {12, -3, 40, 7, 7, -15, 22, 3};

    // Range-for: no index, no off-by-one.
    for (std::int16_t s : samples) {
        std::printf("%d ", s);
    }
    std::printf("\n");

    // Lambda as a predicate. The capture [threshold] copies the value into the lambda.
    const std::int16_t threshold = 10;
    const auto above = std::count_if(samples.begin(), samples.end(),
                                     [threshold](std::int16_t s) { return s > threshold; });

    const auto [min_it, max_it] = std::minmax_element(samples.begin(), samples.end());
    const std::int32_t sum = std::accumulate(samples.begin(), samples.end(), std::int32_t{0});

    std::array<std::int16_t, 8> sorted = samples;     // std::array copies like a value
    std::sort(sorted.begin(), sorted.end());
    const std::int16_t median = sorted[sorted.size() / 2U];

    std::printf("above %d: %ld, min %d, max %d, sum %d, median %d\n", threshold,
                static_cast<long>(above), *min_it, *max_it, sum, median);

    // Transform in place: clamp every sample to 0..30.
    std::transform(samples.begin(), samples.end(), samples.begin(),
                   [](std::int16_t s) { return std::clamp<std::int16_t>(s, 0, 30); });

    // Search.
    const auto it = std::find(samples.begin(), samples.end(), 30);
    std::printf("first clamped value at index %ld\n", static_cast<long>(it - samples.begin()));
    return 0;
}
