# Chapter 07: Type-safe interfaces and error handling without exceptions

A good interface makes wrong use fail to compile. This chapter collects the C++ tools that move mistakes from the board to the compiler: scoped enums, `explicit`, the four casts, `[[nodiscard]]`, views such as `std::string_view` and `std::span`, and ways to report errors when exceptions are switched off.

## Why it matters in embedded

In C, a status is an `int`, a buffer is a pointer plus a length that can drift apart, and a returned error code can be ignored silently. On a desk that is a bug; in a car or a factory it is a field failure. Embedded C++ projects usually compile with `-fno-exceptions` (chapter 02), so error handling has to be designed into the types instead.

## 1. `enum class`

```cpp
enum class State : std::uint8_t { Idle, Running, Error };
State s = State::Idle;
// int x = s;                    // error: no implicit conversion to int
// if (s == 0)                   // error
auto raw = static_cast<std::uint8_t>(s);   // explicit when you really need the number
```

Compared with a C `enum`, an `enum class`:
- does not convert to `int` implicitly;
- puts its names in its own scope (`State::Idle`), so two enums can both have `Error`;
- can choose its underlying type (`: std::uint8_t`), which fixes its size in structs and protocols.

With `-Wall`, a `switch` over an enum class warns when a value is not handled, as long as there is no `default:` label. Leave `default:` out on purpose so that adding a value finds every switch that must change.

## 2. `explicit` and conversions

A constructor with one parameter is also an implicit conversion, and so is a conversion operator:

```cpp
class Milliseconds {
public:
    explicit Milliseconds(std::uint32_t v) : v_(v) {}
    explicit operator std::uint32_t() const { return v_; }
private:
    std::uint32_t v_;
};

void sleep_for(Milliseconds ms);
// sleep_for(500);               // error: is 500 milliseconds, ticks or microseconds?
sleep_for(Milliseconds{500});    // the unit is visible at the call site
```

This is a **strong type**: same machine code as a `uint32_t`, but different types cannot be mixed up. The standard library does the same with `std::chrono::duration`. Make every single-argument constructor and every conversion operator `explicit` unless the implicit conversion is the whole point.

## 3. The four casts

| Cast | Use for | Example |
| --- | --- | --- |
| `static_cast` | Conversions the language knows: integer widths, enum ↔ integer, `void*` → `T*`, up/down a class hierarchy without a run-time check | `static_cast<std::uint8_t>(value)` |
| `reinterpret_cast` | Reinterpreting bits: integer ↔ pointer, pointer to an unrelated type. Hardware addresses only | `reinterpret_cast<GpioRegisters*>(0x40020400U)` |
| `const_cast` | Removing `const`, typically to call a C API that forgot it. Writing to a really-`const` object is undefined behaviour | `legacy_write(const_cast<char*>(msg))` |
| `dynamic_cast` | Checked downcast in a polymorphic hierarchy; needs RTTI, so not available with `-fno-rtti` (chapter 11) | |

A C-style cast `(T)x` tries all of them silently, including the dangerous ones, and cannot be searched for. Compile with `-Wold-style-cast` to find them. To view an object's bytes as another type (for example a `float` as a `uint32_t`), `reinterpret_cast` is undefined behaviour; use `std::memcpy` or C++20 `std::bit_cast`.

## 4. `[[nodiscard]]`

```cpp
[[nodiscard]] bool push(std::uint8_t byte);
push(b);                // warning: ignoring return value
```

Put it on every function whose result must be checked: status codes, "was the buffer full?", functions with no side effects. Put it on a type (`class [[nodiscard]] Result`) and every function returning that type is covered. With `-Werror`, an ignored error becomes a build failure.

## 5. Views: `std::string_view` and `std::span`

A **view** refers to data owned by someone else, as a pointer plus a length kept together:

```cpp
std::uint32_t checksum(std::span<const std::uint8_t> bytes);   // instead of (const uint8_t* p, size_t len)
bool is_command(std::string_view line);                         // instead of (const char* s)

std::array<std::uint8_t, 64> frame{};
checksum(frame);                                  // array, std::vector, C array: all convert
checksum(std::span(frame).first(16));             // a sub-range, still bounded
```

- `std::string_view` (C++17): read-only text, no copy, no `strlen`, no heap. Not necessarily null-terminated: do not pass `.data()` to a function that expects a C string.
- `std::span<T>` (C++20): any contiguous array of `T`; `std::span<T, N>` has a fixed size known at compile time.

A view never owns, so it must not outlive the data (same rule as a reference, chapter 03).

## 6. Error handling without exceptions

| Technique | Use when |
| --- | --- |
| `bool` + `[[nodiscard]]` | Only "worked / did not work" matters (`push` on a full buffer) |
| `enum class` error code + `[[nodiscard]]` | The caller must react differently to different errors |
| `std::optional<T>` (C++17) | A value may legitimately be absent; no error detail needed |
| Result type: value **or** error | The function produces a value and can fail in several ways. C++23 has `std::expected<T, E>`; before that, a small class of your own |
| Assertion / fault handler | The condition is a **bug**, not a run-time situation (chapter 14) |

[examples/command_parser.cpp](examples/command_parser.cpp) parses text commands with `string_view`, returns `std::optional` for a number that may be missing, and a `[[nodiscard]]` `Result<Request, ParseError>` for the command.

### Why not exceptions?
Exceptions are the standard C++ way to report errors, and they are fine on embedded Linux. On a microcontroller most projects turn them off because:
- they need unwind tables and a run-time library: several KB to tens of KB of Flash;
- the time a `throw` takes is hard to bound, which matters for real-time code;
- every function becomes a possible exit point, which complicates code review and certification;
- MISRA C++ and many coding standards restrict or forbid them.

With `-fno-exceptions`, `throw` does not compile, and library functions that would throw (`std::vector::at`, a failing `new`) call `std::abort()` instead. That is one more reason to avoid those functions on an MCU (chapter 08).

When exceptions are enabled, the vocabulary is `try`/`throw`/`catch`, the standard hierarchy based on `std::exception` (`std::runtime_error`, `std::out_of_range`, `std::invalid_argument`, ...), and `noexcept` to promise a function never throws. Move constructors should be `noexcept`, so containers can use them.

## Cost on an MCU

| Feature | Cost |
| --- | --- |
| `enum class`, strong types, `explicit` | None |
| `static_cast` / `reinterpret_cast` / `const_cast` | None beyond the conversion itself |
| `[[nodiscard]]` | None |
| `string_view` / `span` | Two words (pointer + size) instead of one; dynamic-extent `span` passed in two registers |
| `std::optional<T>` | `sizeof(T)` + one byte + padding |
| Result type | Size of value + error + flag |
| Exceptions | Unwind tables, run-time library, unpredictable throw time |

## Pitfalls

- **`default:` in every switch**: hides new enum values from the compiler.
- **A `string_view` to a temporary**: `std::string_view sv = std::string("x") + "y";` dangles at the semicolon.
- **`.data()` of a view passed to `printf("%s")`**: may not be null-terminated.
- **Ignoring results anyway**: `(void)push(b);` silences `[[nodiscard]]`; it should be rare and commented.
- **Using `bool` for everything**: two `bool` parameters next to each other (`configure(true, false)`) are unreadable and easy to swap. Use enums.
- **`dynamic_cast` with `-fno-rtti`**: does not compile; redesign with virtual functions instead (chapter 11).

## Exercise

1. Replace `int adc_read(uint16_t* out)` (0 = success, -1 = timeout, -2 = not calibrated) with a C++ interface using an `enum class` and `[[nodiscard]]`, then with `std::optional`, then with a result type. Which one fits best and why?
2. Add a `"RATE"` limit of 1..1000 to `command_parser.cpp`, with its own error value. Compile with `-Wswitch -Werror` before updating `to_string`.
3. Change a function taking `(const std::uint8_t* data, std::size_t len)` to `std::span<const std::uint8_t>`. Compare the assembly on Cortex-M: what changed?

> **Applied in the Edge Vision Node**
> In [edge-vision-stm32](https://github.com/Amir-Mansoori/edge-vision-stm32) the C ring buffer returns a status (`R_OK`, `R_Full`) that the UART callback ignores. In the C++ migration, `push` and `pop` become `[[nodiscard]]` and dropped bytes are counted; the line buffer is planned to hand complete command lines to the parser as `std::string_view`, and the image protocol functions to take `std::span` instead of pointer and length pairs.
