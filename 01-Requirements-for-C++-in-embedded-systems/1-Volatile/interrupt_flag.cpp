// A flag set by an interrupt handler and polled by the main loop.
// On a PC nothing calls the ISR, so main() would wait forever: this file
// is here to be compiled and read, not run.
//
// Safe on a single-core MCU because:
//   - the ISR only sets the flag, main() only reads and clears it;
//   - a bool is read and written in one instruction.
// Anything bigger or shared both ways needs chapter 09 (atomics, critical sections).

volatile bool g_data_ready = false;

extern "C" void USART3_IRQHandler() {  // name as in the STM32 vector table
    g_data_ready = true;
}

void wait_for_data() {
    while (!g_data_ready) {
        // without volatile, -O2 may turn this into an endless loop that
        // reads the flag only once
    }
    g_data_ready = false;
}
