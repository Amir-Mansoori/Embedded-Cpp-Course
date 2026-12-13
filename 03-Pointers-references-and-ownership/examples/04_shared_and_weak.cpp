// shared_ptr and weak_ptr: shared ownership, and what it costs.
// Build: g++ -std=c++17 -Wall -Wextra 04_shared_and_weak.cpp -o ex04 && ./ex04
#include <cstdio>
#include <memory>

namespace {
struct Config {
    int baud = 115200;
    ~Config() { std::printf("  Config destroyed\n"); }
};
}  // namespace

int main() {
    std::weak_ptr<Config> observer;
    {
        auto a = std::make_shared<Config>();       // one allocation: object + control block
        std::printf("use_count = %ld\n", a.use_count());
        {
            std::shared_ptr<Config> b = a;          // copy: count +1 (an atomic increment)
            std::printf("use_count = %ld\n", a.use_count());
        }                                           // b gone: count -1
        observer = a;                               // weak_ptr: watches, does not own
        std::printf("use_count = %ld, expired = %d\n", a.use_count(), observer.expired());
    }                                               // last owner gone -> destroyed
    std::printf("expired = %d\n", observer.expired());

    std::printf("sizeof(Config*)              = %zu\n", sizeof(Config*));
    std::printf("sizeof(unique_ptr<Config>)   = %zu\n", sizeof(std::unique_ptr<Config>));
    std::printf("sizeof(shared_ptr<Config>)   = %zu (pointer + control block pointer)\n",
                sizeof(std::shared_ptr<Config>));
    return 0;
}
