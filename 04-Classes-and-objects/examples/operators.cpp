// Operator overloading for a value type: fixed-point Q16.16 numbers.
// Build: g++ -std=c++17 -Wall -Wextra operators.cpp -o operators && ./operators
#include <cstdint>
#include <cstdio>

class Fixed {
public:
    constexpr Fixed() = default;
    static constexpr Fixed from_int(std::int32_t v) { return Fixed(v * kOne); }
    static constexpr Fixed from_raw(std::int32_t raw) { return Fixed(raw); }

    constexpr std::int32_t raw() const { return raw_; }
    double to_double() const { return static_cast<double>(raw_) / kOne; }

    // Member operators: the left operand is *this.
    constexpr Fixed& operator+=(Fixed rhs) { raw_ += rhs.raw_; return *this; }

    // Non-member (friend) operators: symmetric, both operands convert the same way.
    friend constexpr Fixed operator+(Fixed a, Fixed b) { return a += b; }
    friend constexpr Fixed operator*(Fixed a, Fixed b) {
        return Fixed(static_cast<std::int32_t>(
            (static_cast<std::int64_t>(a.raw_) * b.raw_) / kOne));
    }
    friend constexpr bool operator==(Fixed a, Fixed b) { return a.raw_ == b.raw_; }

private:
    static constexpr std::int32_t kOne = 1 << 16;
    constexpr explicit Fixed(std::int32_t raw) : raw_(raw) {}
    std::int32_t raw_ = 0;
};

// Computed by the compiler: no code, no RAM.
static_assert(Fixed::from_int(2) * Fixed::from_int(3) == Fixed::from_int(6), "fixed-point multiply");

int main() {
    const Fixed gain = Fixed::from_raw(98304);       // 1.5
    Fixed v = Fixed::from_int(10);
    v += Fixed::from_int(2);
    std::printf("(10 + 2) * 1.5 = %.3f\n", (v * gain).to_double());
    return 0;
}
