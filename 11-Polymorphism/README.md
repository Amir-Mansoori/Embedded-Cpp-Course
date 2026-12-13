# Chapter 11: Polymorphism

*Polymorphism* means one interface, many implementations: the application calls `read()` on "a sensor" and gets a temperature, a light level or a fake value in a unit test. C++ offers it in two forms: **dynamic** (inheritance and virtual functions, decided at run time) and **static** (templates, decided at compile time). This chapter covers inheritance, virtual functions and their real cost, and when to use templates instead.

## Why it matters in embedded

Interfaces are how firmware becomes testable and portable: the protocol code talks to "a transport", the control loop to "a sensor", and the concrete class can be the real driver, a simulator or a test fake. Virtual functions have a reputation for being expensive on microcontrollers; in reality they cost one pointer per object and one indirect call, which is usually fine, but you should know exactly what you pay and when templates are the better tool.

## 1. Inheritance

A derived class inherits the members of its base class and can add its own:

```cpp
class Peripheral {
public:
    bool enabled() const { return enabled_; }
protected:                       // visible to derived classes, not to users
    bool enabled_ = false;
};

class Timer : public Peripheral {
public:
    void start() { enabled_ = true; }
};
```

| Inheritance | Base `public` members become | Base `protected` members become | Meaning |
| --- | --- | --- | --- |
| `public` | public | protected | "is a": a `Timer` is a `Peripheral` |
| `protected` | protected | protected | rarely used |
| `private` | private | private | "is implemented using"; prefer a member instead |

`private` members of the base are never accessible in the derived class.

### Construction and destruction order
Base constructor first, then members, then the derived constructor body. Destruction is the exact reverse. Run [examples/slicing_and_destructors.cpp](examples/slicing_and_destructors.cpp) to see it.

### Prefer composition
Inherit to share an **interface**. To reuse **code**, a member object is usually simpler: a `Uart` *has a* ring buffer, it is not *a* ring buffer.

## 2. Virtual functions

A function declared `virtual` in the base can be **overridden** in a derived class. A call through a base pointer or reference then runs the derived version:

```cpp
class ISensor {
public:
    virtual ~ISensor() = default;
    virtual std::int32_t read() = 0;      // pure virtual
};

class TemperatureSensor final : public ISensor {
public:
    std::int32_t read() override { return 2350; }
};

void log(ISensor& s) { std::printf("%ld\n", static_cast<long>(s.read())); }   // run-time dispatch
```

- **`override`**: tells the compiler you intend to override; a typo in the signature becomes an error instead of a silent new function.
- **`final`**: no further overriding or derivation; lets the compiler call the function directly when it knows the exact type (*devirtualisation*).
- **Pure virtual (`= 0`)**: the class is **abstract** and cannot be instantiated; derived classes must implement the function.
- **Interface class**: only pure virtual functions and a virtual destructor, no data. The C++ equivalent of a struct of function pointers in C.

### Virtual destructors
If objects may be destroyed through a base pointer (`delete base_ptr`, `unique_ptr<Base>`), the base destructor must be `virtual`, otherwise only the base part is destroyed (undefined behaviour). If objects are never deleted through the base (typical in firmware with static objects), make the base destructor `protected` and non-virtual instead.

### Object slicing
Copying a derived object into a base **object** keeps only the base part:

```cpp
void by_value(Base b);      // a Derived passed here is sliced to a Base
void by_ref(const Base& b); // keeps the real type
```

Pass polymorphic objects by reference or pointer, never by value. Deleting the copy operations of interface classes prevents accidental slicing.

## 3. How it works: vtables

For each class with virtual functions, the compiler creates a **vtable**: a constant table of function pointers, stored in Flash. Each object gets a hidden pointer to its class's vtable, the **vptr**, set by the constructor. A virtual call loads the vptr, loads the function address from the table and branches to it.

```
TemperatureSensor object (RAM)        vtable for TemperatureSensor (Flash)
+-----------+                         +------------------------------------+
| vptr  ----+-----------------------> | &TemperatureSensor::~TemperatureSensor |
| members   |                         | &TemperatureSensor::read           |
+-----------+                         +------------------------------------+
```

`sizeof` shows the vptr: in [examples/dynamic_vs_static.cpp](examples/dynamic_vs_static.cpp) a struct with one `int32_t` grows from 4 to 16 bytes on a 64-bit PC (8 on a 32-bit Cortex-M) as soon as it has a virtual function.

## 4. Static polymorphism with templates

When the concrete type is known at compile time (and on a microcontroller it almost always is: the board does not change at run time), a template gives the same flexibility with direct, inlinable calls:

```cpp
template <typename Sensor>
void log(Sensor& s) { std::printf("%ld\n", static_cast<long>(s.read())); }

log(temperature);   // instantiated for TemperatureSensor, call inlined
log(fake);          // instantiated for FakeSensor in the unit test
```

The requirements on `Sensor` can be stated with a C++20 concept (chapter 06). The **CRTP** (*curiously recurring template pattern*) adds shared behaviour in a base class without virtual functions: the base is a template on the derived type and calls it through `static_cast<Derived*>(this)`. See `SensorBase` in the example.

| | Virtual functions | Templates / CRTP |
| --- | --- | --- |
| Type chosen | at run time | at compile time |
| Heterogeneous collection (`array<ISensor*, N>`) | yes | no (different types) |
| Call | indirect, rarely inlined | direct, inlinable |
| Per-object cost | one vptr | none |
| Code size | one copy of each function | one copy per instantiation |
| Interface visible in headers | short declarations | the whole implementation |

A common embedded pattern: templates inside a component, where performance matters, and a small virtual interface at the boundaries between components, where it keeps compile times and coupling low.

## 5. RTTI, `dynamic_cast` and multiple inheritance

- **RTTI** (`typeid`, `dynamic_cast`) asks an object for its real type at run time. It needs type-info tables and is usually disabled with `-fno-rtti` (chapter 02). Needing it is often a sign that a virtual function is missing: instead of "if it is a `TemperatureSensor`, do X", give the interface a function that does X.
- **Multiple inheritance** is safe and common for interfaces (`class Uart : public IByteSink, public IByteSource`). Inheriting *data* from two bases leads to ambiguity and the diamond problem; avoid it.
- **Upcasting** (derived to base) is implicit and always safe. **Downcasting** with `static_cast` is unchecked; use it only when the type is guaranteed by design.

## 6. Pointers to members (aside)

A pointer to a member function stores "which method", without an object; combined with an object it can be called. It occasionally appears in table-driven state machines:

```cpp
using Handler = void (Machine::*)();
Handler h = &Machine::on_idle;
(machine.*h)();
```

A `switch` over an `enum class` or a table of lambdas is usually easier to read.

## Cost on an MCU

| Feature | Flash | RAM | Time |
| --- | --- | --- | --- |
| Non-virtual inheritance | None | None | None |
| vtable | One table per class, a few words | None | |
| vptr | | One pointer per object | Set in the constructor |
| Virtual call | | | Two loads + indirect branch; usually not inlined |
| `final` / known type | | | Devirtualised to a direct call |
| Templates / CRTP | One copy per instantiation | None | Direct, inlinable |
| RTTI | Type-info tables for every polymorphic class | | |

## Pitfalls

- **Missing virtual destructor** when deleting through a base pointer.
- **Slicing** by passing polymorphic objects by value.
- **Forgetting `override`**: a signature mismatch (`const` missing, different parameter type) silently declares a new function.
- **Calling a virtual function from a constructor or destructor**: during construction the object is still of the base type, so the base version runs (or a pure virtual call aborts).
- **Deep hierarchies**: hard to follow and test. Prefer flat interfaces and composition.
- **Virtual functions in tight ISR paths** where every cycle counts: measure first, then consider templates.

## Exercise

1. Remove `virtual` from `~Base()` in `slicing_and_destructors.cpp` and run it with `-fsanitize=address`. What is reported?
2. Write an `ITransport` interface with `send(std::span<const std::uint8_t>)`, a `UdpTransport` and a `FakeTransport` that stores the last frame. Write the same with a template parameter instead. Compare code size on Cortex-M at `-Os`.
3. Cross-compile `dynamic_vs_static.cpp` for Cortex-M7 and find the vtable in the output of `arm-none-eabi-nm -C` (`vtable for TemperatureSensor`).

> **Applied in the Edge Vision Node**
> In [edge-vision-stm32](https://github.com/Amir-Mansoori/edge-vision-stm32) the image protocol needs to send frames over UDP on the board and into a buffer in unit tests. The C++ migration compares the two designs of this chapter for that transport: a small virtual interface, or a template parameter, and measures both before choosing.
