# Chapter 03: Pointers, references and ownership

Three tools that look alike and answer **two different questions**:

- **Pointer and reference:** *how do I reach an object that lives somewhere else?*
- **Smart pointer:** *who is responsible for destroying that object?*

## Why it matters in embedded

Firmware is full of "somewhere else": peripheral registers at fixed addresses, DMA buffers, a frame buffer in external SDRAM, a byte that an ISR must hand to the main loop. C has only one tool for all of it, the pointer, and a pointer can be null, can be re-pointed, and says nothing about who frees the memory. Most crashes in C firmware come from exactly those three properties. C++ splits the job: **references** for "work on this object", **pointers** where null or re-pointing is really needed, and **ownership types** when something must be destroyed.

## 1. Where objects live

A pointer or reference is just a way to *refer* to an object. The object itself can be in any memory region, and the region depends on **how the object was declared**, not on how you refer to it. (In particular, pointers are not "created on the heap": a pointer is a variable like an `int` and lives wherever you declare it.)

| Storage duration | Declared as | Region on an MCU | Lifetime | Example |
| --- | --- | --- | --- | --- |
| Static | global, `static` local, `static` member | `.data` / `.bss` (RAM), `.rodata` (Flash) if `const` | whole program | `static std::uint8_t rx_data[128];` |
| Automatic | local variable, function parameter | stack | until the end of the block | `std::uint8_t rec_data = 0;` |
| Dynamic | `new`, `malloc`, `make_unique` | heap | until `delete` / `free` / the owner is destroyed | `auto p = std::make_unique<Frame>();` |
| (hardware) | not declared, reached by address | peripheral space | forever | `*reinterpret_cast<volatile std::uint32_t*>(0x40020414U)` |

In C:

```c
static ring_buf rx_rbuf;                     /* the struct:  static RAM (.bss) */
static uint8_t  rx_rbuf_data[128];           /* the bytes:   static RAM (.bss) */
ring_buf_init(&rx_rbuf, rx_rbuf_data, 128);  /* rx_rbuf.buf now holds the address of rx_rbuf_data */
```

Both objects are static and the pointer inside `rx_rbuf` simply stores the address of the array. No heap is involved anywhere.

## 2. Pointers

A pointer is **an address written on a piece of paper**. The paper can be blank (`nullptr`), you can erase it and write another address, and nothing stops the house at that address from having been demolished (a *dangling* pointer).

```cpp
int value = 5;
int* p = &value;     // p holds the address of value
*p = 6;              // dereference: reach the object
p = nullptr;         // allowed: points to nothing
```

### `const` and pointers
Read the declaration from right to left:

| Declaration | Read as | Can change the pointer? | Can change the object? |
| --- | --- | --- | --- |
| `T* p` | pointer to T | yes | yes |
| `const T* p` | pointer to const T | yes | no |
| `T* const p` | const pointer to T | no | yes |
| `const T* const p` | const pointer to const T | no | no |

Hardware registers add `volatile` to the same rules: `volatile std::uint32_t* const reg` is a fixed pointer to a register that must be read and written every time (chapter 01).

### When you still need a pointer in C++
- **"Maybe nothing" is a valid answer**: an optional output, an optional callback. (For values, prefer `std::optional`, chapter 07.)
- **It must be re-pointed later**: a cursor walking through a buffer, a "current state" pointer.
- **Raw memory and hardware**: register addresses, DMA buffers, memory-mapped structs.
- **C interfaces**: anything inside `extern "C"`, HAL calls such as `HAL_UART_Receive_IT(&huart3, &rx_byte, 1)`, and C callbacks. C has no references (not even C23), so every function a C file can call must use pointers (chapter 02).

## 3. References

A reference is **a second name for an existing object**. It is given once, always names a real object, and can never be changed to name a different one.

```cpp
int value = 5;
int& r = value;      // r IS value from now on
r = 7;               // value == 7, no '*' needed
// int& bad;         // error: a reference must be initialised
```

Rules the compiler enforces:
- must be initialised when declared;
- cannot be re-seated: `r = other;` *assigns* `other`'s value to `value`, it does not make `r` refer to `other`;
- has no "null" state;
- `&r == &value`: it has no address of its own that you can observe.

**Under the hood** a reference parameter is usually passed exactly like a pointer: the address goes into a register (`r0`, `r1` ... on Cortex-M). The generated code is the same as the C version. The difference is the **rules**, which remove whole classes of bugs at no cost.

### `const T&` binds to temporaries
```cpp
void log(const std::string& msg);
log("boot");                     // OK: a temporary std::string lives until the call returns
```
A non-const `T&` cannot bind to a temporary, which is why "output" parameters must be real variables.

## 4. Pointer, reference, smart pointer side by side

| | Pointer `T*` | Reference `T&` | `std::unique_ptr<T>` |
| --- | --- | --- | --- |
| Analogy | address on a piece of paper | second name for the house | property deed |
| Can be null | yes | no | yes |
| Can refer to another object later | yes | no | yes (by moving) |
| Owns the object (destroys it) | no | no | **yes** |
| Syntax to use the object | `*p`, `p->x` | `r`, `r.x` | `*u`, `u->x` |
| Typical use | C APIs, hardware, optional | function parameters | single owner of a heap object or a handle |

## 5. Passing parameters

| You want to... | Use | Example |
| --- | --- | --- |
| Read a small value (≤ 2 registers: `int`, `uint8_t`, `float`, small structs) | by value `T` | `void set_baud(std::uint32_t baud)` |
| Read something large without copying | `const T&` | `std::uint32_t checksum(const Frame& f)` |
| Read anything inside a template (T unknown) | `const T&` | `bool push(const T& value)` |
| Write a result into the caller's variable | `T&` | `bool pop(T& out)` |
| Accept "maybe nothing" | `T*` (check for `nullptr`) | `void start(Callback* on_done)` |
| Take ownership | `std::unique_ptr<T>` by value | `void adopt(std::unique_ptr<Job> job)` |

### Walk-through: what happens in `read(T& out)`

[examples/02_pass_by_value_or_reference.cpp](examples/02_pass_by_value_or_reference.cpp):

```cpp
bool read_byte(std::uint8_t& out) {   // 'out' is another name for the caller's variable
    if (g_next >= sizeof kRxData) return false;
    out = kRxData[g_next++];           // writes DIRECTLY into the caller's variable
    return true;
}

std::uint8_t rec_data = 0;             // on the stack, say at 0x2007FF10
read_byte(rec_data);                   // no '&' at the call site
```

1. `rec_data` exists on the stack at `0x2007FF10`, value `0`.
2. The call binds `out` to `rec_data`: inside the function `out` **is** `rec_data`. No copy is made; the compiler passes `0x2007FF10` in a register.
3. `out = ...` writes the byte to `0x2007FF10`.
4. Back in the caller, `rec_data` holds the byte.

Compare **by value**, `bool read_byte(std::uint8_t out)`: `out` is a *copy* at a different address, the byte is written into the copy, and the caller's `rec_data` stays `0`. The example prints the addresses so you can see it.

In C the same function would be `bool read_byte(uint8_t* out)`: the caller must write `&rec_data`, and the function must check `out != NULL`, because nothing prevents a caller from passing `NULL`.

### Returning references
Return a reference only to something that outlives the call: a member of `*this`, a static object, or an element of a container that the caller owns.

```cpp
const Config& config() { static Config c; return c; }   // OK: static lifetime
int& bad() { int x = 0; return x; }                     // dangling: x dies at '}'
```
GCC warns about the second one (`-Wreturn-local-addr`); with `-Werror` it does not compile.

## 6. Ownership and smart pointers

Smart pointers are about **lifetime**: an object created at run time must be destroyed exactly once, and not before everyone has stopped using it. A smart pointer is a small class whose destructor does the clean-up (the RAII idea, chapter 05).

| Type | Ownership | Copy | Overhead vs raw pointer |
| --- | --- | --- | --- |
| `std::unique_ptr<T>` | exactly one owner | no (move only) | none: same size, same code |
| `std::shared_ptr<T>` | several owners, reference counted | yes | 2 pointers per handle, a control block, atomic count updates |
| `std::weak_ptr<T>` | none: observes a `shared_ptr` object | yes | like `shared_ptr` |

```cpp
{
    auto frame = std::make_unique<Frame>();   // allocated
    process(*frame);                          // pass the object, not the ownership
}                                             // frame goes out of scope -> deleted
```

**Rule of thumb:**
- a raw pointer or reference means *"I use it, I do not own it"*;
- `unique_ptr` means *"I own it"*;
- `shared_ptr` means *"we own it together"*, which is rare. Use it only when no single owner can be named.

### Custom deleters: ownership of things that are not memory
`unique_ptr` can call any function on destruction, so it manages *handles* too. [examples/03_unique_ptr_custom_deleter.cpp](examples/03_unique_ptr_custom_deleter.cpp) closes a `FILE*` on every return path. On a microcontroller the same pattern frees an lwIP packet buffer:

```cpp
struct PbufDeleter {
    void operator()(pbuf* p) const { pbuf_free(p); }
};
using PbufPtr = std::unique_ptr<pbuf, PbufDeleter>;

void on_udp_receive(pbuf* raw) {
    PbufPtr p(raw);                 // from here on, pbuf_free is guaranteed
    if (p->len < kHeaderSize) return;   // freed
    handle(*p);
}                                       // freed
```

An empty deleter struct adds no size: `sizeof(PbufPtr) == sizeof(pbuf*)`.

### The heap on a microcontroller
Many embedded projects (and MISRA C++, and most safety standards) forbid dynamic allocation **after start-up**:

- **Fragmentation:** after many allocations and frees of different sizes, a 1 KB request can fail although 10 KB are free in small pieces.
- **Timing:** `malloc` has no fixed upper bound on execution time.
- **Failure handling:** with `-fno-exceptions`, a failing `new` cannot throw `std::bad_alloc`; the program aborts.
- **Verification:** "maximum RAM use" can no longer be read from the map file.

The usual alternatives: objects with static storage, members sized at compile time (`std::array<T, N>`, templates with `N`, chapter 06), and fixed-size pools (chapter 08). Without heap objects there is nothing for a smart pointer to own, so on a bare-metal MCU you meet `unique_ptr` mainly **with custom deleters for handles**. On embedded Linux (a gateway, a Zynq running Linux) the heap is normal and `unique_ptr` is the default way to hold a dynamically created object.

### Never `new`/`delete` by hand
If dynamic allocation is allowed, `std::make_unique<T>(...)` replaces `new T(...)`, and no `delete` appears in your code. Each raw `new` is a place where an early return or a forgotten branch leaks memory.

## Cost on an MCU

| Feature | Flash | RAM | Time |
| --- | --- | --- | --- |
| Reference parameter | same as a pointer | one register or stack slot | same as a pointer |
| `const T&` instead of copying a large `T` | less | less stack | less |
| `unique_ptr<T>` with empty deleter | same as the hand-written `delete`/free call | same as `T*` | same |
| `shared_ptr<T>` | control block code, atomics | 2 pointers per handle + control block | atomic increment/decrement on every copy |
| Heap allocation | allocator code (often several KB) | heap area + fragmentation | unbounded |

Check it yourself: [examples/04_shared_and_weak.cpp](examples/04_shared_and_weak.cpp) prints the sizes.

## Pitfalls

- **Dangling pointer or reference:** referring to a local after its function has returned, or to an element of a container that has since moved its storage.
- **Assuming a reference can be re-seated:** `r = other;` copies the value.
- **Null checks done in the wrong place:** if a function cannot accept "nothing", take a reference and the check disappears; do not take a pointer and forget to check it.
- **Array decay:** `void f(uint8_t buf[64])` is really `void f(uint8_t* buf)`; the size is lost. Pass `std::array<uint8_t, 64>&` or a `std::span` (chapter 07).
- **`shared_ptr` cycles:** two objects that hold `shared_ptr`s to each other are never freed. Make one side a `weak_ptr`.
- **`unique_ptr` to a static object:** its destructor would `delete` memory that was never allocated. Smart pointers are only for objects they really own.
- **References across the C boundary:** a function declared inside `extern "C"` must not take references, because C callers cannot pass them.

## Examples

| File | Shows |
| --- | --- |
| [01_pointer_vs_reference.cpp](examples/01_pointer_vs_reference.cpp) | The house analogy in code |
| [02_pass_by_value_or_reference.cpp](examples/02_pass_by_value_or_reference.cpp) | Output parameters by reference, by pointer and (wrongly) by value, with addresses printed |
| [03_unique_ptr_custom_deleter.cpp](examples/03_unique_ptr_custom_deleter.cpp) | Releasing a C handle on every return path |
| [04_shared_and_weak.cpp](examples/04_shared_and_weak.cpp) | Reference counting and the size of each smart pointer |

Build them all from the repository root (see the [main README](../README.md)), or one by one: `g++ -std=c++17 -Wall -Wextra examples/01_pointer_vs_reference.cpp -o ex01`.

## Exercise

1. A queue class has `push`, `pop`, `size` and `empty`. For each, decide: by value, `T&` or `const T&`? Which member functions should be `const`? Why?
2. Rewrite this C function in C++ so that a null output is impossible and the caller cannot ignore the result (hint: `[[nodiscard]]`, chapter 07):
   ```c
   int adc_read(uint16_t* out);   /* returns 0 on success */
   ```
3. Compile `02_pass_by_value_or_reference.cpp` with `arm-none-eabi-g++ -mcpu=cortex-m7 -mthumb -O2 -S` and compare the code of `read_byte` and `read_byte_c_style`. What is the only difference?
4. Write a `unique_ptr` with a custom deleter for a "critical section" handle: the constructor disables interrupts, the deleter re-enables them. Then ask yourself whether a small dedicated RAII class (chapter 05) would be clearer.

> **Applied in the Edge Vision Node**
> In [edge-vision-stm32](https://github.com/Amir-Mansoori/edge-vision-stm32), the C UART receiver (`firmware/Core/Src/uart_rx.c`) passes its ring buffer and output byte as pointers (`ring_buf_pop(&rx_rbuf, &byte)`). The C++ migration replaces them with a member function and a reference output, `bool pop(T& out)`, while the functions declared in `extern "C"` headers keep pointers. The firmware uses no heap after start-up; the only place a smart pointer is planned is a `unique_ptr` with a `pbuf_free` deleter for lwIP receive buffers.
