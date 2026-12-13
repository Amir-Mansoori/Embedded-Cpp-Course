# Chapter 10: Hardware abstraction

How to put layers between the application and the silicon so that each layer is small, testable and replaceable: register access, drivers, wrappers around the vendor HAL, and the boundaries between them.

## Why it matters in embedded

Firmware that writes registers from everywhere cannot be tested off the board, cannot move to a new chip, and cannot be reviewed because nobody knows which code touches which peripheral. A clear abstraction lets you run most of the code on a PC (chapter 12), swap an STM32 for another MCU by rewriting one layer, and reason about who owns each peripheral. C++ makes these layers cheap: with templates and inlining, a well-designed abstraction compiles down to the same `STR` instruction as hand-written register code.

## 1. Layers

```
Application          "show error on the status LED", "send frame"
   |
Services / protocols  command parser, image protocol, logging
   |
Drivers               OutputPin, Uart, I2cBus, Sensor<...>   (your C++ classes)
   |
Vendor HAL / LL       HAL_UART_Transmit, LL_GPIO_SetOutputPin  (C, generated or supplied)
   |
Registers             GPIOB->BSRR, USART3->TDR                 (CMSIS headers)
```

Rules that keep the layers honest:
- each layer only calls the layer directly below it;
- only the driver layer includes vendor headers (`stm32f7xx_hal.h`);
- the application names things by their **role** (`status_led`, `debug_uart`), not by their pin or instance (`PB0`, `USART3`);
- every peripheral has exactly one owner object.

## 2. Registers in C++

Chapter 01 accessed registers through a struct overlaid on the peripheral address. Two improvements make it safer:

**Describe fields, not magic shifts.** A field is an offset and a width; a small template turns that into constant masks:

```cpp
template <unsigned Offset, unsigned Width>
struct Field {
    static constexpr std::uint32_t kMask = ((1U << Width) - 1U) << Offset;
    static void write(volatile std::uint32_t& reg, std::uint32_t value) {
        const std::uint32_t old = reg;
        reg = (old & ~kMask) | ((value << Offset) & kMask);
    }
};

using Pin7Mode = Field<14U, 2U>;
Pin7Mode::write(GPIOB->MODER, 1U);     // compiles to the same code as the manual version
```

**Use `enum class` for field values** (`PinMode::Output` instead of `1U`), so a wrong value for a field does not compile.

Many projects do not write this by hand but generate it from the vendor's SVD file, or use the vendor's LL (low-layer) library, which provides inline functions with the same result.

## 3. Drivers as classes

A driver class owns one peripheral, exposes operations in the vocabulary of the device, and keeps vendor types out of its public interface where possible:

```cpp
template <unsigned Pin>
class OutputPin {
    static_assert(Pin < 16U, "a GPIO port has 16 pins");
public:
    explicit OutputPin(GpioRegisters& port);
    void set();
    void clear();
    void write(bool on);
private:
    GpioRegisters& port_;
};
```

Making the pin a **template parameter** turns every mask into a constant and an invalid pin into a compile error. Passing the register block **by reference** (instead of hard-coding its address) means the same class runs on the target with the real peripheral and in a unit test with a plain struct in RAM. [examples/register_field.cpp](examples/register_field.cpp) does exactly that.

What to decide at compile time and what at run time:

| Compile time (template parameter, `constexpr`) | Run time (constructor argument) |
| --- | --- |
| Pin number, port, fixed peripheral instance | Baud rate chosen by a configuration command |
| Buffer sizes | Peripheral handle passed for testing |
| Features enabled per board variant | Calibration values read from Flash |

## 4. Wrapping the vendor HAL

You do not have to rewrite the vendor's drivers to get a C++ interface. Wrap the handle:

```cpp
class Uart {
public:
    explicit Uart(UART_HandleTypeDef& handle) : handle_(handle) {}

    [[nodiscard]] bool write(std::span<const std::uint8_t> data, std::uint32_t timeout_ms) {
        return HAL_UART_Transmit(&handle_, data.data(),
                                 static_cast<std::uint16_t>(data.size()), timeout_ms) == HAL_OK;
    }

    Uart(const Uart&) = delete;
    Uart& operator=(const Uart&) = delete;

private:
    UART_HandleTypeDef& handle_;
};

Uart debug_uart(huart3);   // huart3 is still created and initialised by CubeMX code
```

What the wrapper adds: a `span` instead of a pointer and a `uint16_t` length, a `[[nodiscard]]` result instead of an ignorable `HAL_StatusTypeDef`, non-copyability, and one place to change when the HAL changes.

## 5. Namespaces

Group code by component instead of prefixing every name:

```cpp
namespace board {
inline constexpr unsigned kStatusLedPin = 0U;
}
namespace drivers::uart { class Uart; }
namespace protocol::image { struct Header; }
```

- An unnamed namespace (`namespace { ... }`) gives internal linkage to helpers in a `.cpp` file (chapter 02).
- Never write `using namespace` in a header: it leaks into every file that includes it.
- A `board` namespace with one header per board variant is a simple way to keep pin assignments in one place.

## 6. Abstraction for testability

To test the application without hardware, the application must not name the concrete driver. Two ways to achieve that:

| Technique | How | Cost |
| --- | --- | --- |
| **Template parameter** (static polymorphism) | `template <typename Led> void show_error(Led& led, bool e);` | None at run time; the code is instantiated per type |
| **Interface class** (dynamic polymorphism) | `void show_error(ILed& led, bool e);` with `virtual` functions | A vtable per class, an indirect call (chapter 11) |

On the target you pass the real driver; in a unit test you pass a fake that records calls (chapter 12).

## Cost on an MCU

| Feature | Cost |
| --- | --- |
| `Field<>` helpers, `enum class` values | None after inlining (`-O1` and up) |
| Driver class holding a reference | One pointer per object |
| Pin as template parameter | Constants folded; one instantiation per pin used |
| HAL wrapper | One extra call level, usually inlined |
| Interface with virtual functions | vtable in Flash, a pointer per object, indirect calls |

Compare the abstraction against hand-written register code in the disassembly: at `-Os` the inner `set()` / `clear()` should be one `STR` each.

## Pitfalls

- **Abstraction for its own sake**: a `IGpioFactoryProvider` layer adds code and indirection and helps nobody. Add a layer when you need to test, port or share something.
- **Leaking vendor types** (`UART_HandleTypeDef`, `HAL_StatusTypeDef`) into application headers: the application can no longer be compiled on the PC.
- **Read-modify-write on shared registers** from two contexts (main loop and ISR): use atomic set/reset registers like `BSRR`, or protect the access (chapter 09).
- **Hardware access in constructors of global objects**: runs before clocks are configured (chapter 05).
- **Two objects for the same peripheral**: make drivers non-copyable and create each exactly once.

## Exercise

1. Add an `InputPin<Pin>` with a `read()` to the example and test it by writing to `fake_port.IDR`.
2. Wrap `HAL_GPIO_WritePin` in a class with the same interface as `OutputPin`. Use both with `show_error` and compare the generated code at `-Os`.
3. Design the public interface of an I2C temperature-sensor driver so that the application never sees an I2C address or register number. Which values are template parameters, which are constructor arguments?

> **Applied in the Edge Vision Node**
> In [edge-vision-stm32](https://github.com/Amir-Mansoori/edge-vision-stm32) the CubeMX code keeps creating and initialising the peripheral handles (`huart3`, the Ethernet handle) in C. The C++ migration wraps the UART receive path and the UDP transport in classes that hold a reference to those handles, so the protocol and command code above them can be compiled and tested on a PC.
