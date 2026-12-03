#ifndef LAB_BOARD_H
#define LAB_BOARD_H
#include <stdint.h>

void board_init(void);
void log_text(const char *text);
void log_uint(uint32_t value);
void log_hex(uint32_t value, unsigned digits);
_Noreturn void stop_with_error(const char *reason);

#endif
