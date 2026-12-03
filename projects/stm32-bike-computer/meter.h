#ifndef BIKE_METER_H
#define BIKE_METER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum { FIX_TTL_MS = 3000, SPEED_TTL_MS = 3000 };

typedef struct {
    int32_t latitude_e6, longitude_e6;
    uint32_t fix_ms, speed_ms, metres, remainder;
    uint16_t speed_x10;
    bool fix, speed;
    char line[96];
    size_t used;
} Meter;

bool meter_has_fix(const Meter *m, uint32_t now);
bool meter_has_speed(const Meter *m, uint32_t now);
/* Returns true when a supported sentence updates or invalidates a field. */
bool meter_byte(Meter *m, char byte, uint32_t now);

#endif
