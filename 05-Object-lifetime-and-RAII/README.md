# Chapter 05: Object lifetime and RAII

Every object has a beginning (its constructor runs) and an end (its destructor runs). C++ guarantees *when* both happen, and that guarantee is the most useful tool the language offers for embedded code: it is how you make it impossible to forget to re-enable interrupts, release a buffer or unlock a mutex. The technique is called **RAII**, *Resource Acquisition Is Initialisation*.

## Why it matters in embedded

Embedded resources are not only memory: an interrupt mask, a peripheral, a DMA channel, a chip-select line, a mutex, a packet buffer from the network stack. In C each of them is an `acquire()` / `release()` pair, and every early `return` is a chance to skip the `release()`. In C++ the release goes into a destructor and runs on every path, with no run-time cost beyond the call you would have written anyway.

## 1. Constructors

A constructor has the class name and no return type. It runs when the object is created and must leave it in a valid state.

```cpp
class Sensor {
public:
    Sensor() = default;                                // default constructor
    explicit Sensor(std::uint8_t id) : id_(id) {}      // parameterised, with initialiser list
    Sensor(std::uint8_t id, Range r) : id_(id), range_(r) {}
private:
    std::uint8_t id_ = 0U;
    Range range_ = Range::G2;
};
```

- **Use the initialiser list** (`: id_(id)`), not assignments in the body. `const` members and references can only be set there, and members are otherwise default-constructed first and then assigned.
- **Mark single-argument constructors `explicit`**, so `Sensor s = 3;` or passing `3` where a `Sensor` is expected does not compile by accident.
- **Delegating constructors** let one constructor reuse another:
  ```cpp
  Sensor() : Sensor(0U, Range::G2) {}
  ```
- **No error handling path?** A constructor cannot return a status, and with `-fno-exceptions` it cannot throw. Keep constructors trivial (store parameters, no hardware access) and put fallible work in a separate `init()` that returns a result (chapter 07), or use a factory function that returns `std::optional<Sensor>`.

## 2. Destructors

`~ClassName()` runs automatically when the object's lifetime ends:

| Storage | Destructor runs |
| --- | --- |
| Automatic (local) | at the closing `}` of its block, in reverse order of construction |
| Static (global, `static` local) | after `main()` returns, which on bare metal is never |
| Dynamic | when the owning `unique_ptr` is destroyed, or at `delete` |
| Member | after the owning object's destructor body, in reverse declaration order |

Run [examples/lifetime_trace.cpp](examples/lifetime_trace.cpp) to see the order.

A destructor takes no parameters, cannot be overloaded and must not fail. In a base class meant for polymorphic use it must be `virtual` (chapter 11).

## 3. RAII

Acquire in the constructor, release in the destructor, make the object non-copyable:

```cpp
class InterruptLock {
public:
    InterruptLock() : saved_(__get_PRIMASK()) { __disable_irq(); }
    ~InterruptLock() { __set_PRIMASK(saved_); }
    InterruptLock(const InterruptLock&) = delete;
    InterruptLock& operator=(const InterruptLock&) = delete;
private:
    std::uint32_t saved_;
};

bool add_if_below(std::uint32_t limit) {
    InterruptLock lock;              // interrupts off
    if (g_counter >= limit) {
        return false;                // restored
    }
    ++g_counter;
    return true;                     // restored
}
```

Saving and restoring PRIMASK (instead of blindly re-enabling) means locks can nest and the function is safe to call when interrupts are already disabled. [examples/raii_lock.cpp](examples/raii_lock.cpp) runs the same code on a PC with a simulated CPU.

The standard library is full of RAII types: `std::unique_ptr` (memory or a custom handle, chapter 03), `std::lock_guard` / `std::scoped_lock` (mutexes), `std::fstream` (files).

## 4. Copying and moving

Some objects are **values**: copying them makes an independent duplicate (a sample, a configuration). Others **own** something unique: a peripheral, a buffer, a lock. Copying those would give two owners and a double release.

| Special member | Signature | Called for |
| --- | --- | --- |
| Copy constructor | `T(const T&)` | `T b = a;` |
| Copy assignment | `T& operator=(const T&)` | `b = a;` |
| Move constructor | `T(T&&) noexcept` | `T b = std::move(a);`, returning a local |
| Move assignment | `T& operator=(T&&) noexcept` | `b = std::move(a);` |
| Destructor | `~T()` | end of lifetime |

**Move** transfers the resource: the new object takes the pointer or handle, and the old one is left empty but valid. `std::move` itself does nothing at run time; it only marks the object as "you may steal from me".

### Rule of zero, three and five

- **Rule of zero (prefer this):** write none of the five. Build the class from members that already manage themselves (`std::array`, `std::unique_ptr`, other RAII types) and the compiler generates correct versions. [examples/copy_and_move.cpp](examples/copy_and_move.cpp) shows a copyable `Sample` and a move-only `Image`, neither with a hand-written special member.
- **Rule of five:** if you must write one of them (typically the destructor, because the class releases a raw handle), think about all five, and either implement or `= delete` each.
- **Non-copyable hardware objects:** a class that represents a single peripheral should delete copy and usually move too:
  ```cpp
  Uart(const Uart&) = delete;
  Uart& operator=(const Uart&) = delete;
  ```

A hand-written copy that does a *deep copy* (allocate, copy the bytes) is common in textbooks and rare in firmware, where large buffers should not be copied implicitly at all.

## 5. Objects before `main()`

Objects with static storage duration are constructed by the startup code (`__libc_init_array`, chapter 01, section 4) **before `main()`**, while the clock is still the reset default and no peripheral is initialised.

- Keep their constructors **trivial or `constexpr`**: store configuration, do not touch hardware. A `constexpr` constructor lets the compiler place the object in `.data` / `.bss` with no start-up code at all; C++20 `constinit` makes this a compile-time check.
- Do the hardware part in an explicit `init()` called from `main()` after clocks and pins are configured.
- **Static initialisation order fiasco:** the order of construction of globals in *different* files is unspecified. A global whose constructor uses another file's global may see it unconstructed. Fix it by keeping constructors trivial, or by using a function-local static (constructed on first use):
  ```cpp
  Logger& logger() { static Logger instance; return instance; }
  ```
  Function-local statics get a hidden guard variable and, by default, thread-safe guards; on bare metal these are cheap, but an ISR must not be the first user.

## 6. `new`, `delete` and placement new

Objects with dynamic storage are created with `new` and destroyed with `delete` (chapter 03 explains why firmware usually avoids this after start-up, and why `make_unique` replaces raw `new`). **Placement new** constructs an object in memory you already have, for example a static buffer or a pool block, without allocating:

```cpp
alignas(Sensor) static std::byte storage[sizeof(Sensor)];
Sensor* s = new (storage) Sensor(3U);   // construct in place, no heap
s->~Sensor();                           // destroy explicitly
```

This is how memory pools and containers such as `std::optional` work internally. You rarely write it yourself.

## Cost on an MCU

| Feature | Cost |
| --- | --- |
| Constructor / destructor | The code in them, usually inlined; nothing extra |
| RAII lock vs manual disable/enable | Identical machine code |
| Global object with non-trivial constructor | An entry in `.init_array` + start-up time |
| Function-local static with non-trivial constructor | A guard variable and a check on every call |
| `= delete` | None (compile-time only) |
| Move of a class holding a pointer | Copying a pointer and nulling the source |
| Copy of a class holding an array | A `memcpy` of the whole array: watch for accidental copies of big objects |

## Pitfalls

- **Hardware access in a global object's constructor**: runs before clock and pin configuration.
- **Forgetting `explicit`**: an integer silently turns into an object.
- **Initialiser list order**: members are initialised in declaration order, not list order.
- **Using a moved-from object** as if it still held the resource.
- **Accidental copies**: passing a large object by value, or `auto x = big_object;` instead of `auto& x = ...`.
- **Throwing (or failing) in a destructor**: destructors must always succeed.
- **Destructors that "never run"**: on bare metal, global destructors never run. Do not rely on them to save state at shutdown.

## Exercise

1. Run `lifetime_trace` and predict each line before reading it. Add a member object to `Tracer` and check the order.
2. Write a `ChipSelect` RAII class for an SPI transfer: the constructor drives the CS pin low, the destructor drives it high. Make it non-copyable. How does it behave with an early `return` on a CRC error?
3. Give `Image` in `copy_and_move.cpp` a copy constructor that does a deep copy. Then remove it again and explain why a firmware project would rather not have one.

> **Applied in the Edge Vision Node**
> In [edge-vision-stm32](https://github.com/Amir-Mansoori/edge-vision-stm32) the C `ring_buf_init()` and `line_buf_init()` calls are replaced by constructors and default member initialisers, so a buffer is valid as soon as it exists. The planned `UartRx` object gets static storage and a trivial constructor, and starts the HAL reception in an explicit start function called after `MX_USART3_UART_Init()`, because global constructors run before the peripherals are configured.
