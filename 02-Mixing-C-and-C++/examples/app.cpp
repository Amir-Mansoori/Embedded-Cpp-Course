// C++ code that calls C (legacy_driver) and is called from C (main.c).
#include "app.h"

#include <cstdint>

#include "legacy_driver.h"

namespace app {
namespace {                       // internal linkage, the C++ way to say 'static'
constexpr std::uint8_t kChannel = 3U;
std::uint32_t g_steps = 0U;
}  // namespace

// Overloading: two functions with the same name. Only possible because C++
// "mangles" the parameter types into the symbol name.
std::uint32_t scale(std::uint16_t raw) { return raw * 2U; }
float scale(float raw) { return raw * 2.0F; }
}  // namespace app

extern "C" void app_init(void) {
    legacy_driver_init();
}

extern "C" int app_step(void) {
    ++app::g_steps;
    return static_cast<int>(app::scale(legacy_driver_read(app::kChannel)));
}
