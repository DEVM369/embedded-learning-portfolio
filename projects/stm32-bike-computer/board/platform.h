#ifndef BIKE_PLATFORM_H
#define BIKE_PLATFORM_H
#include "../meter.h"

void hardware_init(void);
uint32_t milliseconds(void);
int gps_next(void); /* -1 empty, -2 overflow/lost synchronization */
void debug_text(const char *text);
void lcd_select(bool active);
void lcd_command_mode(bool command);
void lcd_send(uint8_t b);
void lcd_reset(bool active);
void lcd_backlight(void);
void delay_ms(uint32_t interval);
bool page_button(void);
#endif
