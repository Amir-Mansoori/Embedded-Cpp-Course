# Chapter 04: Classes and objects

A **class** groups data with the functions that operate on it, and decides who may touch the data. An **object** is one instance of a class, holding real values.

## Why it matters in embedded

A C module typically has a `struct` and a set of functions taking a pointer to it (`ring_buf_push(ring_buf* b, ...)`). Nothing stops other code from writing `b->head = 7` and breaking the module. A class keeps the same memory layout and the same machine code, but lets the compiler enforce the rules: the data is private, the object is valid from the moment it exists, and functions that only read are marked as such. That is the main reason to use C++ on a microcontroller at all.

## 1. From a C struct to a class

```c
/* C */
typedef struct { uint8_t count; bool state; } debouncer;
void debouncer_init(debouncer* d);
bool debouncer_update(debouncer* d, bool raw);
```

```cpp
// C++
class Debouncer {
public:
    explicit Debouncer(std::uint8_t stable_samples);
    bool update(bool raw);
    bool pressed() const;
private:
    const std::uint8_t required_;
    std::uint8_t count_ = 0U;
    bool state_ = false;
};
```

- The object pointer disappears from the parameter lists: inside a member function it is the implicit `this`.
- `init()` becomes a **constructor**, which cannot be forgotten (chapter 05).
- The data is `private`: only member functions can change it, so they can guarantee the **invariant** (for example `count_ < required_`).

The full class is in [examples/debouncer.cpp](examples/debouncer.cpp). `sizeof(Debouncer)` is 8 bytes, the same as the equivalent C struct: member functions take no space in the object.

## 2. Access specifiers

| Specifier | Accessible from |
| --- | --- |
| `public` | everywhere: this is the interface |
| `protected` | the class and classes derived from it (chapter 11) |
| `private` | only the class itself (and its friends) |

`struct` and `class` are the same thing in C++, except that members of a `struct` are public by default. A common convention: `struct` for passive data with no invariant (a register layout, a protocol header), `class` for anything with private data and behaviour.

## 3. Member functions and `this`

Member functions can be defined inside the class (implicitly `inline`, typical for small functions and templates) or outside with the scope operator `::`:

```cpp
// debouncer.h
class Debouncer {
public:
    bool update(bool raw);
};

// debouncer.cpp
bool Debouncer::update(bool raw) { /* ... */ }
```

Inside a member function, `this` is a pointer to the object the function was called on. You rarely need to write it, except to return the object itself, which allows chaining:

```cpp
class UartConfig {
public:
    UartConfig& baud(std::uint32_t b) { baud_ = b; return *this; }
    UartConfig& parity(Parity p)      { parity_ = p; return *this; }
private:
    std::uint32_t baud_ = 115200U;
    Parity parity_ = Parity::None;
};

UartConfig cfg = UartConfig{}.baud(9600U).parity(Parity::Even);
```

## 4. Member initialisation

Give every data member a **default member initialiser** in the class, and use the constructor's **initialiser list** for values that come from outside:

```cpp
class Debouncer {
public:
    explicit Debouncer(std::uint8_t stable_samples) : required_(stable_samples) {}
private:
    const std::uint8_t required_;    // const: must be set in the initialiser list
    std::uint8_t count_ = 0U;         // default member initialiser
    bool state_ = false;
};
```

Members are initialised **in the order they are declared in the class**, whatever the order in the initialiser list. `-Wall` warns (`-Wreorder`) when the two orders differ.

## 5. `const` member functions and `const` objects

A member function marked `const` promises not to modify the object; the compiler checks it. Only `const` member functions can be called on a `const` object or through a `const&`:

```cpp
bool pressed() const { return state_; }

void report(const Debouncer& d) {
    d.pressed();        // OK
    // d.update(true);  // error: update() is not const
}
```

Mark every member function that does not modify the object as `const`. It documents the interface and lets callers pass `const&` (chapter 03).

A member declared `mutable` can be changed even in a `const` function. Use it only for things that do not change the observable state, such as a cache or a statistics counter.

## 6. Static members

A `static` data member exists once for the whole class, not once per object; a `static` member function has no `this`.

```cpp
class Debouncer {
public:
    static constexpr std::uint8_t kDefaultSamples = 5U;   // compile-time constant, no storage
    static std::uint32_t instances() { return instances_; }
private:
    static inline std::uint32_t instances_ = 0U;          // C++17: defined right here
};
```

Before C++17 a non-constant static data member had to be defined once in a `.cpp` file (`std::uint32_t Debouncer::instances_ = 0;`). Static member functions are useful as C callbacks, because they have no hidden `this` parameter (chapter 09).

## 7. Operator overloading

Operators can be defined for your own types, so a value type reads like a built-in one. [examples/operators.cpp](examples/operators.cpp) defines a fixed-point number:

```cpp
friend constexpr Fixed operator*(Fixed a, Fixed b) { /* 64-bit multiply, shift */ }
Fixed y = x * gain;
```

Guidelines:
- overload operators only when the meaning is obvious (`+` for addition, `==` for equality);
- implement compound operators (`+=`) as members and binary operators (`+`) as non-members built on them;
- keep the usual semantics: `a + b` does not modify `a`.

Assignment operators (`=`) belong to object lifetime and are covered in chapter 05.

## 8. Friends

A `friend` function or class may access private members:

```cpp
class Fixed {
    friend constexpr Fixed operator+(Fixed a, Fixed b);   // may read raw_
    std::int32_t raw_ = 0;
};
```

Friendship is granted by the class, never taken. Typical good uses are symmetric operators, and a test fixture that needs to inspect internals. Frequent friendship usually means the class boundary is in the wrong place.

## 9. Abstract data types

A well-designed class is an **abstract data type**: users know *what* it does from its public interface, not *how*. The `Debouncer` could count samples, use a shift register or a timer; callers would not change. This is what lets you replace a module, or test it on the PC with fake inputs (chapter 12).

## Cost on an MCU

| Feature | Cost |
| --- | --- |
| Member function | Same as a C function with the object pointer as first argument |
| `private` / `public` | None: checked at compile time only |
| `const` member function | None |
| Static data member | One global object, like a C `static` |
| Object size | Sum of the members plus padding, like a C struct (no hidden data unless the class has virtual functions, chapter 11) |
| Operators on small value types | Usually inlined completely |

## Pitfalls

- **Public data with an invariant**: as soon as two members must agree with each other, make them private.
- **Getters and setters for everything**: a class whose every member has a `get`/`set` pair is a struct with extra steps. Offer operations (`update`, `reset`), not raw access.
- **Uninitialised members**: a member without an initialiser holds garbage in automatic objects. Give every member a default.
- **Forgetting `const`**: then a `const&` parameter cannot call the function, and people stop using `const&`.
- **Huge objects on the stack**: a class containing a 4 KB array is a 4 KB local variable. Give such objects static storage on an MCU.

## Exercise

1. Convert a C module you know (struct + functions) into a class. Compare `sizeof` and the code size of both versions with `arm-none-eabi-size`.
2. Add a `reset()` to `Debouncer`. Should it be `const`? Add a `static` counter of how many `Debouncer` objects exist.
3. In `operators.cpp`, add `operator-` and a `static_assert` that checks it at compile time.

> **Applied in the Edge Vision Node**
> In [edge-vision-stm32](https://github.com/Amir-Mansoori/edge-vision-stm32) the C ring buffer and line buffer (`firmware/Core/Src/uart_rx.c`, a struct plus `ring_buf_init/push/pop`) are being turned into classes with private indices, constructors instead of `init` functions, and `const` query functions such as `empty()` and `size()`.
