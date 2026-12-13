// Work done by the compiler: constexpr tables, static_assert, if constexpr, literals.
// Build: g++ -std=c++17 -Wall -Wextra compile_time.cpp -o compile_time && ./compile_time
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <type_traits>

// 1. A CRC-8 lookup table computed at compile time: it ends up in Flash (.rodata),
//    with no start-up code and no RAM.
constexpr std::array<std::uint8_t, 256> make_crc8_table(std::uint8_t poly) {
    std::array<std::uint8_t, 256> table{};
    for (std::size_t i = 0; i < table.size(); ++i) {
        auto crc = static_cast<std::uint8_t>(i);
        for (int bit = 0; bit < 8; ++bit) {
            crc = static_cast<std::uint8_t>((crc & 0x80U) ? ((crc << 1) ^ poly) : (crc << 1));
        }
        table[i] = crc;
    }
    return table;
}
constexpr auto kCrc8Table = make_crc8_table(0x07U);

constexpr std::uint8_t crc8(const std::uint8_t* data, std::size_t len) {
    std::uint8_t crc = 0U;
    for (std::size_t i = 0; i < len; ++i) {
        crc = kCrc8Table[crc ^ data[i]];
    }
    return crc;
}

// 2. static_assert: check assumptions while compiling, not on the board.
constexpr std::uint8_t kCheck[] = {'1', '2', '3', '4', '5', '6', '7', '8', '9'};
static_assert(crc8(kCheck, sizeof kCheck) == 0xF4U, "CRC-8 check value");   // standard check value

// 3. User-defined literals: units in the source code.
constexpr std::uint32_t operator""_kHz(unsigned long long f) { return static_cast<std::uint32_t>(f * 1000U); }
constexpr std::uint32_t operator""_MHz(unsigned long long f) { return static_cast<std::uint32_t>(f * 1000000U); }

constexpr std::uint32_t kSysClk = 216_MHz;
constexpr std::uint32_t kTickRate = 1_kHz;
constexpr std::uint32_t kReload = kSysClk / kTickRate - 1U;
static_assert(kReload <= 0x00FFFFFFU, "SysTick reload value is only 24 bits");

// 4. if constexpr: choose code at compile time depending on the type.
template <typename T>
void print_value(T v) {
    if constexpr (std::is_floating_point_v<T>) {
        std::printf("float: %.2f\n", static_cast<double>(v));
    } else if constexpr (std::is_signed_v<T>) {
        std::printf("signed: %ld\n", static_cast<long>(v));
    } else {
        std::printf("unsigned: %lu\n", static_cast<unsigned long>(v));
    }
}

int main() {
    const std::uint8_t msg[] = {0x01, 0x02, 0x03};
    std::printf("crc8 = 0x%02X, SysTick reload = %u\n", crc8(msg, sizeof msg),
                static_cast<unsigned>(kReload));
    print_value(3.3F);
    print_value(-5);
    print_value(7U);
    return 0;
}
