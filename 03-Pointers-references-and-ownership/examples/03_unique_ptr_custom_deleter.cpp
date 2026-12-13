// unique_ptr for a resource that is not heap memory.
// The deleter runs on every exit path, including early returns.
// Build: g++ -std=c++17 -Wall -Wextra 03_unique_ptr_custom_deleter.cpp -o ex03 && ./ex03
#include <cstdio>
#include <memory>

namespace {

// A C API that hands out a handle you must release: fopen/fclose here,
// pbuf_alloc/pbuf_free in lwIP, or a HAL "lock/unlock" pair.
struct FileCloser {
    void operator()(std::FILE* f) const {
        std::printf("  FileCloser: fclose\n");
        std::fclose(f);
    }
};
using FilePtr = std::unique_ptr<std::FILE, FileCloser>;

bool write_log(const char* path, int value) {
    FilePtr file(std::fopen(path, "w"));
    if (!file) {
        return false;                     // nothing was opened, nothing to close
    }
    if (value < 0) {
        std::printf("  early return\n");
        return false;                     // fclose still runs here
    }
    std::fprintf(file.get(), "value=%d\n", value);   // .get(): the raw pointer for the C API
    return true;                          // ...and here
}

}  // namespace

int main() {
    std::printf("write_log(42):\n");
    write_log("/tmp/ch03_log.txt", 42);
    std::printf("write_log(-1):\n");
    write_log("/tmp/ch03_log.txt", -1);

    std::printf("sizeof(FILE*)   = %zu\n", sizeof(std::FILE*));
    std::printf("sizeof(FilePtr) = %zu (an empty deleter costs nothing)\n", sizeof(FilePtr));
    return 0;
}
