// Pointer vs reference vs smart pointer: the house analogy in code.
// Build: g++ -std=c++17 -Wall -Wextra 01_pointer_vs_reference.cpp -o ex01 && ./ex01
#include <cstdio>
#include <memory>

int main() {
    int value = 5;

    // Pointer: an address written on a piece of paper.
    int* p = &value;          // holds the ADDRESS of value
    *p = 6;                   // '*' reaches the object
    std::printf("after *p = 6:  value = %d\n", value);
    p = nullptr;              // allowed: the paper is now blank

    // Reference: a second name for the same object.
    int& r = value;           // must be initialised, can never be null
    r = 7;                    // no '*': r IS value
    std::printf("after r = 7:   value = %d\n", value);
    std::printf("&value = %p, &r = %p (same address)\n",
                static_cast<void*>(&value), static_cast<void*>(&r));

    // Smart pointer: the property deed. It points to the object AND owns it.
    {
        auto sp = std::make_unique<int>(8);   // int created on the heap
        *sp = 9;                              // used like a pointer
        std::printf("*sp = %d\n", *sp);
    }                                         // sp destroyed -> int deleted

    return 0;
}
