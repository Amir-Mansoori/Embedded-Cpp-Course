/* A C header that can be included from C and from C++. */
#ifndef LEGACY_DRIVER_H
#define LEGACY_DRIVER_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

void legacy_driver_init(void);
uint16_t legacy_driver_read(uint8_t channel);

#ifdef __cplusplus
}
#endif

#endif /* LEGACY_DRIVER_H */
