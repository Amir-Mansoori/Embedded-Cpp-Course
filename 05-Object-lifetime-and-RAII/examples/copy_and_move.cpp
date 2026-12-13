// Copy vs move, and the rule of zero.
// Build: g++ -std=c++17 -Wall -Wextra copy_and_move.cpp -o copy_and_move && ./copy_and_move
#include <array>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <utility>

// Rule of zero: no destructor, no copy/move functions written by hand.
// The members already know how to copy themselves, so the compiler-generated
// versions are correct.
struct Sample {
    std::uint32_t timestamp = 0U;
    std::array<std::int16_t, 3> accel{};
};

// A class that owns a resource: here a heap block, to keep the example short.
// unique_ptr makes it move-only automatically, again with the rule of zero.
class Image {
public:
    explicit Image(std::size_t bytes) : data_(std::make_unique<std::uint8_t[]>(bytes)), size_(bytes) {}
    std::size_t size() const { return size_; }
    bool empty() const { return data_ == nullptr; }
private:
    std::unique_ptr<std::uint8_t[]> data_;
    std::size_t size_ = 0U;
};

int main() {
    Sample a{};
    a.timestamp = 42U;
    Sample b = a;                                 // copy: b is independent of a
    b.timestamp = 43U;
    std::printf("a.timestamp = %u, b.timestamp = %u\n",
                static_cast<unsigned>(a.timestamp), static_cast<unsigned>(b.timestamp));

    Image img(64U * 64U);
    // Image copy = img;                          // error: copying would mean two owners
    Image moved = std::move(img);                 // move: ownership transferred, no copy of 4 KB
    std::printf("moved.size() = %zu, img.empty() = %d\n", moved.size(), img.empty());
    return 0;
}
