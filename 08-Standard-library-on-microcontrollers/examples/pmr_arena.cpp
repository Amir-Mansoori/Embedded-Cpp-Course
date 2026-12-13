// std::pmr: standard containers that allocate from a static buffer instead of the heap.
// Build: g++ -std=c++20 -Wall -Wextra pmr_arena.cpp -o pmr_arena && ./pmr_arena
#include <array>
#include <cstddef>
#include <cstdio>
#include <memory_resource>
#include <vector>

int main() {
    static std::array<std::byte, 1024> arena;                 // all the memory this vector may use
    std::pmr::monotonic_buffer_resource resource(arena.data(), arena.size(),
                                                 std::pmr::null_memory_resource());
    // null_memory_resource as upstream: when the arena is full, allocation fails
    // instead of silently falling back to the heap.

    std::pmr::vector<int> values(&resource);
    values.reserve(64);                                        // one allocation, from the arena
    for (int i = 0; i < 10; ++i) {
        values.push_back(i * i);
    }
    std::printf("size %zu, capacity %zu, first %d, last %d\n", values.size(), values.capacity(),
                values.front(), values.back());
    return 0;
}
