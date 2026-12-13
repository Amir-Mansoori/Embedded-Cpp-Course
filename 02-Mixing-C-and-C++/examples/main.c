/* Plays the role of the CubeMX-generated main.c: plain C calling into C++. */
#include <stdio.h>

#include "app.h"

int main(void) {
    app_init();
    printf("app_step() = %d\n", app_step());
    return 0;
}
