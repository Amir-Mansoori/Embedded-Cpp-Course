/* C code, compiled with a C compiler (think: CubeMX or a vendor stack). */
#include "legacy_driver.h"

static uint8_t s_initialised; /* internal linkage: invisible to other files */

void legacy_driver_init(void) { s_initialised = 1U; }

uint16_t legacy_driver_read(uint8_t channel) {
    return s_initialised ? (uint16_t)(100U + channel) : 0U;
}
