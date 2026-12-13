// A small file to try the tools on:
//   clang-tidy sample.cpp -- -std=c++20
//   cppcheck --enable=all sample.cpp
#include <array>
#include <cstdint>

class Accumulator {
public:
    void add(std::uint16_t v) { total_ += v; }
    [[nodiscard]] std::uint32_t total() const { return total_; }

private:
    std::uint32_t total_ = 0U;
};

int main() {
    constexpr std::array<std::uint16_t, 3> kValues = {1U, 2U, 3U};
    Accumulator acc;
    for (const std::uint16_t v : kValues) {
        acc.add(v);
    }
    return static_cast<int>(acc.total()) == 6 ? 0 : 1;
}
