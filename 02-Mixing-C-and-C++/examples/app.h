/* The C++ application exposes a C entry point, so C code (main.c) can call it. */
#ifndef APP_H
#define APP_H

#ifdef __cplusplus
extern "C" {
#endif

void app_init(void);
int app_step(void);

#ifdef __cplusplus
}
#endif

#endif /* APP_H */
