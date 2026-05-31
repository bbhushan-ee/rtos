#ifndef APP_TOUCH_H
#define APP_TOUCH_H

#include <stdbool.h>
#include <stdint.h>

bool app_touch_init(void);
bool app_touch_read(uint16_t *x, uint16_t *y, bool *pressed);

#endif
