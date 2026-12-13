// When are constructors and destructors called? Run it and read the trace.
// Build: g++ -std=c++17 -Wall -Wextra lifetime_trace.cpp -o lifetime_trace && ./lifetime_trace
#include <cstdio>

class Tracer {
public:
    explicit Tracer(const char* name) : name_(name) { std::printf("  construct %s\n", name_); }
    ~Tracer() { std::printf("  destroy   %s\n", name_); }
    Tracer(const Tracer&) = delete;             // not copyable (see section 4)
    Tracer& operator=(const Tracer&) = delete;
private:
    const char* name_;
};

Tracer g_global("global");                      // constructed BEFORE main()

void function_with_static() {
    static Tracer s_local("function-local static");   // constructed on first call only
}

int main() {
    std::printf("main() starts\n");
    Tracer a("a");
    {
        Tracer b("b");
        std::printf("  end of inner block\n");
    }                                           // b destroyed here
    function_with_static();
    function_with_static();                     // not constructed again
    std::printf("main() returns\n");
    return 0;                                   // a, then the static, then the global
}
