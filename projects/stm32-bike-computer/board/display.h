#ifndef BIKE_DISPLAY_H
#define BIKE_DISPLAY_H
#include "../meter.h"
void display_init(void);
void display_update(const Meter *m, uint32_t now, bool coordinates);
#endif
