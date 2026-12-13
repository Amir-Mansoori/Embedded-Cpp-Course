// Two classic inheritance bugs: object slicing and a missing virtual destructor.
// Build: g++ -std=c++20 -Wall -Wextra slicing_and_destructors.cpp -o slicing && ./slicing
#include <cstdio>
#include <memory>

class Base {
public:
    Base() { std::printf("  Base()\n"); }
    virtual ~Base() { std::printf("  ~Base()\n"); }   // remove 'virtual' and ~Derived() is skipped
    virtual const char* who() const { return "Base"; }
};

class Derived : public Base {
public:
    Derived() { std::printf("  Derived()\n"); }
    ~Derived() override { std::printf("  ~Derived()\n"); }
    const char* who() const override { return "Derived"; }
};

void by_value(Base b) { std::printf("  by value:     %s (sliced)\n", b.who()); }
void by_reference(const Base& b) { std::printf("  by reference: %s\n", b.who()); }

int main() {
    std::printf("construction order:\n");
    {
        Derived d;
        std::printf("calls:\n");
        by_value(d);         // copies only the Base part
        by_reference(d);
        std::printf("destruction order:\n");
    }
    std::printf("delete through a base pointer:\n");
    std::unique_ptr<Base> p = std::make_unique<Derived>();
    p.reset();               // needs the virtual destructor
    return 0;
}
