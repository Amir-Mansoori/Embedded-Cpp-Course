#ifndef GPIO_H
#define GPIO_H

#include <cstddef>
#include <cstdint>

// Register layout of one GPIO port on STM32F7 (RM0410, GPIO register map).
struct GpioRegisters {
    volatile std::uint32_t MODER;    // 0x00 mode
    volatile std::uint32_t OTYPER;   // 0x04 output type
    volatile std::uint32_t OSPEEDR;  // 0x08 output speed
    volatile std::uint32_t PUPDR;    // 0x0C pull-up / pull-down
    volatile std::uint32_t IDR;      // 0x10 input data
    volatile std::uint32_t ODR;      // 0x14 output data
    volatile std::uint32_t BSRR;     // 0x18 bit set / reset (write only)
    volatile std::uint32_t LCKR;     // 0x1C lock
    volatile std::uint32_t AFR[2];   // 0x20, 0x24 alternate function
};

// The struct must match the hardware exactly.
static_assert(offsetof(GpioRegisters, BSRR) == 0x18U, "GPIO register layout mismatch");
static_assert(sizeof(GpioRegisters) == 0x28U, "GPIO register block size mismatch");

namespace stm32f767 {

constexpr std::uintptr_t kRccBase      = 0x40023800U;
constexpr std::uintptr_t kRccAhb1enr   = kRccBase + 0x30U;
constexpr std::uint32_t  kGpioBEnBit   = 1U << 1;   // RCC_AHB1ENR.GPIOBEN
constexpr std::uintptr_t kGpioBBase    = 0x40020400U;

inline volatile std::uint32_t& rcc_ahb1enr() {
    return *reinterpret_cast<volatile std::uint32_t*>(kRccAhb1enr);
}

inline GpioRegisters& gpiob() {
    return *reinterpret_cast<GpioRegisters*>(kGpioBBase);
}

}  // namespace stm32f767

#endif  // GPIO_H
