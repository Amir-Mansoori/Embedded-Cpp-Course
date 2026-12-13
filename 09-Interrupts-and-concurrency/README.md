# Chapter 09: Interrupts and concurrency

An interrupt can stop your main loop between any two instructions and run other code that touches the same data. An RTOS adds tasks that preempt each other, a DMA engine writes memory on its own, and a multi-core chip runs code truly in parallel. This chapter covers how to share data safely in all of these cases with C++: what `volatile` does not do, what `std::atomic` and critical sections do, how memory ordering works, and how to connect C interrupt callbacks to C++ objects.

## Why it matters in embedded

Concurrency bugs are the hardest bugs in firmware: they depend on timing, appear once a week, disappear under the debugger, and get worse with optimisation. Most come from three misunderstandings: believing `volatile` makes access atomic, forgetting that `x++` is three instructions, and ignoring that the compiler and the CPU may reorder memory accesses.

## 1. Rules for interrupt handlers

- **Keep it short:** move the byte, set a flag, push to a queue, return. Do the work in the main loop or a task.
- **Never block:** no busy-waits on other peripherals, no `HAL_Delay()`, no mutexes, no blocking RTOS calls (use the `FromISR` variants).
- **No heap, no `printf`:** both are slow, non-reentrant and may take locks.
- **Only lock-free atomics** (`is_always_lock_free`, section 3).
- **Know which data is shared** with which context, and protect every shared access.

## 2. `volatile` is not synchronisation

Chapter 01 introduced `volatile`: it forces every access to happen, which is required for hardware registers. It does **not**:
- make a read-modify-write such as `count++` indivisible;
- make a 64-bit access indivisible on a 32-bit core;
- stop the compiler or the CPU from reordering it with *non-volatile* accesses around it.

```cpp
volatile std::uint32_t g_count;      // shared with an ISR
g_count++;                           // LDR, ADDS, STR: an interrupt between LDR and STR loses its increment
```

`volatile` is still enough for one special case: a flag of at most 32 bits that one side only writes and the other only reads, with no other data attached to it. As soon as the flag *announces* other data ("the buffer is ready"), you need ordering (section 4).

## 3. `std::atomic`

`std::atomic<T>` makes every access indivisible and lets you choose the ordering:

```cpp
std::atomic<std::uint32_t> g_count{0};
g_count.fetch_add(1, std::memory_order_relaxed);   // indivisible increment
```

On ARM Cortex-M3/M4/M7, atomics of 8, 16 and 32 bits are **lock-free**: loads and stores are plain instructions, read-modify-write operations use the exclusive-access instructions `LDREX`/`STREX` in a retry loop. On Cortex-M0/M0+ (no `LDREX`/`STREX`) and for 64-bit types, the library falls back to a lock, which in an ISR can deadlock. Check it at compile time:

```cpp
static_assert(std::atomic<std::uint32_t>::is_always_lock_free, "an ISR must never wait for a lock");
```

## 4. Memory ordering

Both the compiler and the CPU may reorder memory accesses as long as a single thread cannot tell. Another context *can* tell. Ordering arguments say which reorderings are forbidden:

| Order | Guarantee | Typical use |
| --- | --- | --- |
| `relaxed` | The operation itself is atomic; no ordering with other accesses | Statistics counters |
| `release` (store) | Everything written before it is visible to whoever *acquires* the value | "Data is ready": publish |
| `acquire` (load) | Everything read after it sees what was written before the matching *release* | "Is data ready?": consume |
| `seq_cst` (default) | One global order of all `seq_cst` operations | When in doubt; slightly more expensive |

The **publish pattern**, used by every lock-free queue:

```cpp
// producer (ISR)                          // consumer (main loop)
data_ = sample;                            if (full_.load(std::memory_order_acquire)) {
full_.store(true, std::memory_order_release);     out = data_;      // complete, guaranteed
                                                  full_.store(false, std::memory_order_release);
                                           }
```

[examples/mailbox_acquire_release.cpp](examples/mailbox_acquire_release.cpp) runs this with two threads on the PC; compile it with `-fsanitize=thread`, then change the orders to `relaxed` and ThreadSanitizer reports the race. On a single-core Cortex-M the CPU itself does not reorder in a way an interrupt could observe, but **the compiler does**, so the ordering arguments are still required; on a Cortex-M7 they also emit a `DMB` barrier where needed.

### Single-producer single-consumer queues
The same idea extends to a ring buffer shared by one ISR (producer) and the main loop (consumer), without any critical section:
- the producer writes only the **head** index, the consumer writes only the **tail** index;
- each side reads the other's index with `acquire` and publishes its own with `release`;
- the element is written *before* the head is published, and read *before* the tail is published.

Getting the details right is a good exercise (see the end of this chapter).

## 5. Critical sections

When several variables must change together, or the operation is not a single atomic instruction, block the other context for a short time:

| Mechanism | Blocks | Cost |
| --- | --- | --- |
| `__disable_irq()` / restore PRIMASK | All maskable interrupts | Two instructions; adds latency to every interrupt |
| `BASEPRI` (M3/M4/M7) | Interrupts at or below a priority | Two instructions; high-priority interrupts keep running |
| Disable one interrupt in the NVIC | Only the one ISR that shares the data | A register write each way |
| RTOS mutex | Other tasks, never ISRs | Context switches; priority inheritance |

Wrap whichever you use in an RAII class (chapter 05), so it is always released:

```cpp
{
    InterruptLock lock;              // saves PRIMASK, disables interrupts
    head_ = new_head;
    count_ = new_count;
}                                    // restores PRIMASK
```

Keep critical sections to a few instructions: measure interrupt latency if you are not sure.

## 6. Connecting C interrupt callbacks to C++ objects

Interrupt vectors and HAL callbacks are C functions with fixed names and no "user data" pointer. The usual bridge is a C function that forwards to an object with static storage:

```cpp
UartReceiver g_uart3_rx(huart3);

extern "C" void HAL_UART_RxCpltCallback(UART_HandleTypeDef* huart) {
    if (g_uart3_rx.owns(huart)) {
        g_uart3_rx.on_byte_received();
    }
}
```

Alternatives: a `static` member function (it has no `this`, so it can be a C callback) plus a static pointer to the instance; or, where the C API offers a `void* context`, a captureless lambda that casts the context back to the object. [examples/callback_bridge.cpp](examples/callback_bridge.cpp) shows the first form with a simulated HAL.

## 7. DMA and caches (Cortex-M7)

A DMA engine reads and writes RAM without the CPU. On a Cortex-M7 with the data cache enabled, the CPU may be working on a cached copy:
- **CPU → DMA (transmit):** clean the cache lines of the buffer before starting the DMA (`SCB_CleanDCache_by_Addr`), or the DMA sends stale RAM content.
- **DMA → CPU (receive):** invalidate the cache lines after the DMA completes (`SCB_InvalidateDCache_by_Addr`), or the CPU reads stale cache content.
- Align DMA buffers to the 32-byte cache line and size them in multiples of 32 bytes, so maintenance does not touch neighbouring variables.
- Alternatively, configure a non-cacheable region with the MPU and place the buffers there with a linker section. This is what the STM32 Ethernet driver does for its descriptors and buffers.
- DTCM RAM is not cached but is not reachable by every DMA master; check the bus matrix in the reference manual.

## 8. RTOS tasks

With an RTOS, tasks preempt each other as interrupts do, with a few additions:
- use the RTOS queue, semaphore and mutex primitives, or `std::atomic` for single values;
- a **mutex** has priority inheritance to avoid **priority inversion**; a binary semaphore does not;
- ISRs talk to tasks through `FromISR` API variants and task notifications;
- function-local statics with constructors use thread-safe guards (chapter 05); check that your toolchain's guard implementation is RTOS-aware before relying on it.

## Cost on an MCU

| Feature | Cost |
| --- | --- |
| `std::atomic<uint32_t>` load/store, relaxed | A plain `LDR`/`STR` |
| acquire/release on Cortex-M7 | Plus a `DMB` barrier (a few cycles) |
| `fetch_add` etc. | `LDREX`/`STREX` loop, a few cycles |
| PRIMASK critical section | ~4 instructions + added interrupt latency |
| Cache maintenance by address | Proportional to the buffer size |

## Pitfalls

- **`volatile` for data shared between tasks or with a DMA buffer descriptor**: not enough.
- **`count++` shared with an ISR**: lost updates.
- **Reading a multi-word value in two steps**: torn reads (timestamps, 64-bit counters).
- **Critical sections that call other functions**: their length is no longer obvious.
- **Re-enabling interrupts unconditionally**: breaks callers that had them disabled. Save and restore.
- **A non-lock-free atomic in an ISR**: deadlock.
- **`printf` in an ISR for debugging**: changes the timing and may hang. Toggle a GPIO and use a logic analyser instead.
- **Forgetting the cache on the Cortex-M7**: works with the cache off in debug, fails in release.

## Exercise

1. Write a single-producer single-consumer `RingBuffer<T, N>` following section 4. Test it on the PC with one producer thread and one consumer thread under `-fsanitize=thread`, pushing a counter and checking the consumer sees every value in order.
2. In `mailbox_acquire_release.cpp`, change both orders to `relaxed`. Does the program still print 0 torn on your PC? What does ThreadSanitizer say, and why does that matter more than the output?
3. Cross-compile the mailbox for `-mcpu=cortex-m7` and `-mcpu=cortex-m0plus`. Find the `DMB` instructions, and explain the difference for `fetch_add`.
4. A 64-bit millisecond counter is incremented in the SysTick ISR. Write a function that reads it consistently from the main loop without disabling interrupts.

> **Applied in the Edge Vision Node**
> In [edge-vision-stm32](https://github.com/Amir-Mansoori/edge-vision-stm32) the UART receive interrupt (`HAL_UART_RxCpltCallback` in `firmware/Core/Src/uart_rx.c`) pushes each byte into a ring buffer that the main loop drains; in C the head and tail indices are plain variables. The C++ migration plans to turn this into a single-producer single-consumer `RingBuffer` with atomic indices, and forwards the HAL callback to a `UartRx` object. The data cache is currently disabled; turning it on for performance will require the cache rules of section 7 for the Ethernet DMA descriptors and buffers.
