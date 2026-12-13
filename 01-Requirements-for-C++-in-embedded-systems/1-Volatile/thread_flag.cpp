// Stopping a worker thread with a flag.
//
// Common mistake: making the flag `volatile bool`. volatile does not
// synchronise threads; writing a non-atomic variable in one thread while
// another reads it is a data race (undefined behaviour), even if it
// "works" on your PC. Use std::atomic.
//
// Build: g++ -std=c++17 -Wall -Wextra -pthread thread_flag.cpp -o thread_flag
// Check: add -fsanitize=thread and change the flag to `volatile bool`:
//        ThreadSanitizer reports the race.

#include <atomic>
#include <chrono>
#include <iostream>
#include <thread>

namespace {
std::atomic<bool> g_stop_requested{false};

void worker() {
    while (!g_stop_requested.load()) {
        std::cout << "Working..." << std::endl;
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }
    std::cout << "Stop request received. Exiting." << std::endl;
}
}  // namespace

int main() {
    std::thread t(worker);
    std::this_thread::sleep_for(std::chrono::seconds(2));
    g_stop_requested.store(true);
    t.join();
    return 0;
}
