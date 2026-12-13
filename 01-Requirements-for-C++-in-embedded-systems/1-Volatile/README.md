# Volatile variables

`volatile` tells the compiler: *this object can change, or be read, by something the compiler cannot see, so perform every read and every write exactly as written in the source.*

Without `volatile`, the optimizer is allowed to keep a variable in a CPU register, merge two writes into one, or delete a loop whose condition "can never change". That is correct for normal memory, and wrong for memory that hardware touches.

## When `volatile` is the right tool

| Situation | Example file | Why `volatile` is needed |
| --- | --- | --- |
| Reading a hardware status register | [polling_register.cpp](polling_register.cpp) | The peripheral sets the READY bit; the CPU never writes it |
| Writing a command and waiting for an acknowledgement | [wait_for_ack.cpp](wait_for_ack.cpp) | Both registers live in the peripheral, every access has a side effect |
| A flag set in an interrupt handler and polled in `main()` | [interrupt_flag.cpp](interrupt_flag.cpp) | The compiler cannot see that the ISR is ever called |
| Memory written by DMA | (see chapter 09) | The DMA engine writes RAM behind the CPU's back |

## When `volatile` is **not** enough

`volatile` only forces the access to happen. It does **not** make the access atomic, and it does **not** stop the CPU or the compiler from reordering it relative to other, non-volatile memory accesses.

1. **Threads.** Sharing a variable between two threads (on a PC, or two FreeRTOS tasks) needs `std::atomic` or a mutex. A plain or `volatile` variable written by one thread and read by another is a **data race**, which is undefined behaviour in C++. [thread_flag.cpp](thread_flag.cpp) shows the correct version with `std::atomic<bool>`.
2. **Read-modify-write.** `counter++` on a `volatile` variable is still three steps (load, add, store). If an interrupt fires between the load and the store, one increment is lost.
3. **Data larger than one bus access.** A `volatile uint64_t` on a 32-bit Cortex-M is read in two halves; an interrupt in the middle gives a torn value.

A single `volatile bool` flag that only the ISR sets and only `main()` clears is safe on a single-core Cortex-M, because one byte is read and written in one instruction. As soon as you share more than that, use a critical section or `std::atomic` (chapter 09).

> **Rule of thumb:** `volatile` is for *hardware*. `std::atomic` is for *concurrency*. On a microcontroller an ISR is a bit of both, which is why chapter 09 is dedicated to it.

## Try it

```
g++ -std=c++17 -Wall -Wextra -pthread thread_flag.cpp -o thread_flag && ./thread_flag
```

The other three files only make sense on a microcontroller (they dereference peripheral addresses). They compile on a PC so you can read the generated assembly with `g++ -O2 -S`: try removing `volatile` from `polling_register.cpp` and see the loop disappear, or turn into an endless loop that never reads the register again.

## References

- [cppreference: cv (const and volatile) type qualifiers](https://en.cppreference.com/w/cpp/language/cv)
- [cppreference: std::atomic](https://en.cppreference.com/w/cpp/atomic/atomic)
