# Chapter 08: The standard library on a microcontroller

The C++ standard library is not "too big for embedded" as a whole. Large parts of it are templates that generate exactly the code you use and never touch the heap; other parts allocate memory, pull in the whole formatting machinery or call `abort()` on failure. This chapter sorts them, and shows how to keep the useful containers without a general-purpose heap.

## Why it matters in embedded

Hand-written loops, sorts, searches and buffers are where bugs hide. `std::array`, the algorithms and lambdas give you tested building blocks with zero overhead. At the same time, a single `#include <iostream>` or an innocent `std::vector::push_back` can add tens of kilobytes of Flash or a heap allocation in an interrupt. You need to know which is which.

## 1. What to use, what to avoid

| Use freely (no heap, no hidden cost) | Use with care | Avoid on a small MCU |
| --- | --- | --- |
| `<array>`, `<span>`, `<string_view>` | `<functional>`: `std::function` may allocate for large captures | `<iostream>`, `<sstream>`, `<fstream>`: very large, use `snprintf` |
| `<algorithm>`, `<numeric>` | `<string>`, `<vector>`, `<map>`, `<deque>`: heap; fine at start-up or with `std::pmr` | `std::shared_ptr`: control block, atomics |
| `<optional>`, `<variant>`, `<tuple>`, `<utility>` | `<chrono>`: types are free, clocks need a port to your timer | `<regex>`, `<locale>` |
| `<type_traits>`, `<limits>`, `<concepts>`, `<bit>` | `<atomic>`: free for sizes the core supports natively (chapter 09) | `<thread>`, `<mutex>`: need an OS port (fine with an RTOS that provides one) |
| `<cstdint>`, `<cstddef>`, `<cstring>` | `<cmath>`: `float` functions are fine on an FPU, `double` costs more on a single-precision FPU | Anything that throws, with `-fno-exceptions`: it aborts instead |

The **Embedded Template Library** ([ETL](https://www.etlcpp.com)) offers fixed-capacity versions of the standard containers (`etl::vector<T, N>`, `etl::string<N>`, `etl::map<K, V, N>`) for projects with no heap at all.

## 2. Containers

| Container | Storage | Notes |
| --- | --- | --- |
| `std::array<T, N>` | Inside the object | Fixed size, copyable, knows its size. Replaces C arrays |
| `std::vector<T>` | Heap, grows by reallocating | Contiguous. `reserve()` once at start-up to avoid reallocations |
| `std::string` | Heap (small strings inline) | Prefer `std::string_view` and fixed buffers on an MCU |
| `std::deque`, `std::list` | Heap, one allocation per node or block | Rarely the right choice |
| `std::map`, `std::set` | Heap, one node per element, sorted tree | `std::array` + `std::sort` + `std::lower_bound` is often better for small fixed tables |
| `std::unordered_map`, `std::unordered_set` | Heap, hash table | Same |
| `std::stack`, `std::queue`, `std::priority_queue` | Adapters over a container | Inherit its allocation behaviour |

Common member functions: `size()`, `empty()`, `front()`, `back()`, `data()`, `begin()`/`end()`. `operator[]` is unchecked; `at()` checks and throws (aborts with `-fno-exceptions`).

## 3. Iterators and range-for

Algorithms work on **ranges** given as a pair of iterators. For contiguous containers an iterator is essentially a pointer.

```cpp
for (auto it = samples.begin(); it != samples.end(); ++it) { use(*it); }
for (std::int16_t s : samples) { use(s); }      // the same, without the noise
for (auto& s : samples) { s = 0; }               // by reference to modify
```

## 4. Lambdas and function objects

A **lambda** is an unnamed function object written inline. The capture list says what it may use from the surrounding scope:

```cpp
const std::int16_t threshold = 10;
auto above = [threshold](std::int16_t s) { return s > threshold; };   // copy capture
auto count = std::count_if(samples.begin(), samples.end(), above);
```

| Capture | Meaning |
| --- | --- |
| `[]` | Nothing; converts to a plain function pointer (usable as a C callback) |
| `[x]`, `[=]` | Copies |
| `[&x]`, `[&]` | References: the lambda must not outlive `x` |
| `[this]` | The current object |

A lambda is a small class with `operator()`; calling it through `auto` or a template parameter is inlined like a normal function. Storing it in `std::function` adds type erasure, an indirect call and, for captures larger than a small internal buffer, a heap allocation. For callbacks on an MCU, prefer a template parameter, a plain function pointer plus a `void*` context, or a fixed-size alternative such as `etl::delegate`. `std::bind` is obsolete; use a lambda.

## 5. Algorithms

| Task | Algorithms |
| --- | --- |
| Search | `find`, `find_if`, `binary_search`, `lower_bound`, `any_of`, `all_of`, `none_of` |
| Count, sum | `count`, `count_if`, `accumulate`, `reduce` |
| Min/max | `min_element`, `max_element`, `minmax_element`, `clamp` |
| Modify | `fill`, `copy`, `transform`, `replace_if`, `reverse`, `rotate` |
| Sort | `sort`, `stable_sort` (may allocate), `partial_sort`, `nth_element` |

[examples/algorithms.cpp](examples/algorithms.cpp) computes count, min, max, sum and median of a sample window and clamps it in place, with no loop written by hand.

`std::sort` uses no heap. `std::stable_sort` and `std::inplace_merge` try to allocate a temporary buffer (and fall back to a slower method if they cannot).

## 6. Memory without a general-purpose heap

### Fragmentation
After many allocations and frees of different sizes, free memory is split into small pieces. A request can fail although the total free memory is large, and the failure appears after days of run time. This, plus unbounded allocation time, is why firmware avoids `malloc` after start-up (chapter 03).

### Fixed-block pools
A pool hands out blocks of one size from a static array. Allocation and release are O(1), there is no fragmentation, and the worst case is known at compile time. [examples/fixed_pool.cpp](examples/fixed_pool.cpp) implements one with a free list and uses placement new (chapter 05) to construct objects in its blocks. RTOSes and network stacks use the same idea (lwIP's `memp` pools, FreeRTOS static allocation).

### Allocators and `std::pmr`
Standard containers take an **allocator** parameter that decides where their memory comes from. Writing a classic allocator is tedious; C++17 **polymorphic memory resources** make it simple:

```cpp
static std::array<std::byte, 1024> arena;
std::pmr::monotonic_buffer_resource resource(arena.data(), arena.size(),
                                             std::pmr::null_memory_resource());
std::pmr::vector<int> values(&resource);        // allocates only from 'arena'
```

`null_memory_resource()` as the fallback makes an overflow fail loudly instead of reaching the heap. See [examples/pmr_arena.cpp](examples/pmr_arena.cpp). A monotonic resource never frees individual allocations, which suits "allocate everything at start-up". `std::pmr::unsynchronized_pool_resource` reuses freed blocks.

## Cost on an MCU

| Feature | Flash | RAM | Time |
| --- | --- | --- | --- |
| `std::array`, iterators, range-for | Same as a C array | Same | Same |
| Algorithms with lambdas | The instantiated code only; usually inlined | None extra | Same as a hand-written loop |
| `std::vector` / `std::string` | Allocator + container code | Heap | Allocation on growth |
| `std::function` | Type-erasure code per signature | Object + possible heap | Indirect call |
| `<iostream>` | Often 100 KB+ | Several KB | Slow |
| `printf` family (newlib-nano) | A few KB; floats need `-u _printf_float` | Stack | Slow, but bounded |

Measure every new header you pull in with `arm-none-eabi-size` before and after.

## Pitfalls

- **`#include <iostream>` "just for debugging"**: the size stays when you forget to remove it.
- **Iterator invalidation**: `push_back` on a `vector` may reallocate; every pointer, reference and iterator into it then dangles.
- **`at()` with `-fno-exceptions`**: an out-of-range index aborts the program.
- **`[&]` captures in a stored callback**: the referenced locals are gone when the callback runs.
- **`std::function` in an ISR**: possible indirect heap use and an extra indirection.
- **`std::map` for ten fixed entries**: a sorted `std::array` with `lower_bound` is smaller and faster.

## Exercise

1. Rewrite a hand-written "find the maximum and its index" loop with `std::max_element`. Compare code size at `-Os`.
2. Build an empty `main()` with and without `#include <iostream>` and one `std::cout <<`, cross-compiled with `-specs=nano.specs`. Compare with `arm-none-eabi-size`.
3. Make `FixedPool` thread-safe for use from an ISR and the main loop. Which operations must be protected (chapter 09)?
4. Replace `std::pmr::vector` in `pmr_arena.cpp` by `etl::vector<int, 64>`, or write your own fixed-capacity version (chapter 06 has a start).

> **Applied in the Edge Vision Node**
> The C++ migration of [edge-vision-stm32](https://github.com/Amir-Mansoori/edge-vision-stm32) uses `std::array` for its buffers and plans algorithms and `std::string_view` for command parsing, with no `<iostream>`, `std::vector` or `std::string`. lwIP allocates its packet buffers from its own fixed pools, so the heap is not used after start-up. The planned Linux gateway, by contrast, uses the full standard library.
