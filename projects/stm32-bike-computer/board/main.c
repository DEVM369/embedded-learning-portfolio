#include "display.h"
#include "platform.h"

int main(void)
{
    static Meter m;
    hardware_init();
    display_init();
    uint32_t refreshed = milliseconds() - 1000u, key_changed = milliseconds();
    bool coordinates = false, stable = false, last_key = false;
    for (;;) {
        int byte;
        while ((byte = gps_next()) >= 0) meter_byte(&m, (char)byte, milliseconds());
        if (byte == -2) { m.used = 0; m.speed = false; }
        uint32_t now = milliseconds();
        bool key = page_button();
        if (key != last_key) { last_key = key; key_changed = now; }
        if (key != stable && now - key_changed >= 35u) {
            stable = key;
            if (key) { coordinates = !coordinates; refreshed = now - 1000u; }
        }
        if (now - refreshed >= 1000u) {
            display_update(&m, now, coordinates);
            refreshed = now;
        }
    }
}
