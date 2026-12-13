// A class template with a non-type parameter: a vector with fixed capacity, no heap.
// Build: g++ -std=c++17 -Wall -Wextra static_vector.cpp -o static_vector && ./static_vector
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <type_traits>

template <typename T, std::size_t Capacity>
class StaticVector {
    static_assert(Capacity > 0U, "StaticVector needs a capacity of at least 1");
    static_assert(std::is_trivially_copyable_v<T>, "this simple version only supports trivially copyable types");

public:
    bool push_back(const T& value) {
        if (size_ == Capacity) {
            return false;                      // full: no exception, no reallocation
        }
        data_[size_++] = value;
        return true;
    }

    std::size_t size() const { return size_; }
    static constexpr std::size_t capacity() { return Capacity; }
    const T& operator[](std::size_t i) const { return data_[i]; }

    const T* begin() const { return data_.data(); }
    const T* end() const { return data_.data() + size_; }

private:
    std::array<T, Capacity> data_{};
    std::size_t size_ = 0U;
};

// Function template: works for every type that supports operator<.
template <typename T>
constexpr const T& clamp_max(const T& value, const T& max) {
    return (max < value) ? max : value;
}

struct Point {
    std::int16_t x;
    std::int16_t y;
};

int main() {
    StaticVector<std::uint16_t, 4> adc;        // the compiler generates one class...
    StaticVector<Point, 2> points;             // ...and a second, separate one

    constexpr std::uint16_t kRaw[] = {100U, 4000U, 2000U, 300U, 999U};
    for (std::uint16_t v : kRaw) {
        if (!adc.push_back(clamp_max<std::uint16_t>(v, 3300U))) {
            std::printf("full, dropped %u\n", static_cast<unsigned>(v));
        }
    }
    for (std::uint16_t v : adc) {
        std::printf("%u ", static_cast<unsigned>(v));
    }
    std::printf("\n");

    points.push_back({1, 2});
    std::printf("sizeof(StaticVector<uint16_t, 4>) = %zu\n", sizeof(adc));
    std::printf("sizeof(StaticVector<Point, 2>)    = %zu\n", sizeof(points));
    return 0;
}
