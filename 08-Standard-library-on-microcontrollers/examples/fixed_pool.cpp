// A fixed-block memory pool: deterministic allocation from a static array,
// no fragmentation. Allocation and release are O(1).
// Build: g++ -std=c++20 -Wall -Wextra fixed_pool.cpp -o fixed_pool && ./fixed_pool
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <new>

template <std::size_t BlockSize, std::size_t BlockCount>
class FixedPool {
    static_assert(BlockSize >= sizeof(void*), "a free block stores the next-pointer");
    static_assert(BlockSize % alignof(std::max_align_t) == 0U,
                  "every block must stay aligned; round BlockSize up");

public:
    FixedPool() {
        // Thread every block onto the free list.
        for (std::size_t i = 0; i < BlockCount; ++i) {
            auto* block = reinterpret_cast<FreeBlock*>(&storage_[i * BlockSize]);
            block->next = free_;
            free_ = block;
        }
    }
    FixedPool(const FixedPool&) = delete;
    FixedPool& operator=(const FixedPool&) = delete;

    [[nodiscard]] void* allocate() {
        if (free_ == nullptr) {
            return nullptr;                 // exhausted: the caller decides what to do
        }
        FreeBlock* block = free_;
        free_ = block->next;
        ++used_;
        return block;
    }

    void release(void* p) {
        auto* block = static_cast<FreeBlock*>(p);
        block->next = free_;
        free_ = block;
        --used_;
    }

    std::size_t used() const { return used_; }

private:
    struct FreeBlock { FreeBlock* next; };
    alignas(std::max_align_t) std::array<std::byte, BlockSize * BlockCount> storage_{};
    FreeBlock* free_ = nullptr;
    std::size_t used_ = 0U;
};

struct Packet {
    std::uint16_t id;
    std::uint8_t payload[30];
};

int main() {
    static FixedPool<32U, 4U> pool;                 // 32-byte blocks: Packet fits, alignment kept
    static_assert(sizeof(Packet) <= 32U);      // static: lives in .bss, sized at compile time

    Packet* a = new (pool.allocate()) Packet{1U, {}};   // placement new into a pool block
    Packet* b = new (pool.allocate()) Packet{2U, {}};
    std::printf("used = %zu (a id %u, b id %u)\n", pool.used(),
                static_cast<unsigned>(a->id), static_cast<unsigned>(b->id));

    a->~Packet();                                  // trivial here, but the correct pairing
    pool.release(a);
    std::printf("used = %zu after release\n", pool.used());

    void* p = nullptr;
    int got = 0;
    while ((p = pool.allocate()) != nullptr) {
        ++got;
    }
    std::printf("allocated %d more blocks before the pool ran out\n", got);
    return 0;
}
