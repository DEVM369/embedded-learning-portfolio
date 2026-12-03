#include "meter.h"
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Each line is a millisecond timestamp, one space and one NMEA sentence.
   A timestamp alone observes the state without supplying a new GPS message. */
int main(int argc, char **argv)
{
    if (argc != 2) { fprintf(stderr, "usage: meter REPLAY.txt\n"); return 2; }
    FILE *stream = fopen(argv[1], "r");
    if (!stream) { perror(argv[1]); return 1; }
    Meter meter = {0};
    char line[256];
    puts("ms,fix,latitude_e6,longitude_e6,speed_x10,trip_m");
    while (fgets(line, sizeof line, stream)) {
        char *end;
        unsigned long long parsed = strtoull(line, &end, 10);
        if (end == line || parsed > UINT32_MAX || (*end != ' ' && *end != '\r' && *end != '\n' && *end != '\0')
            || (!strchr(line, '\n') && !feof(stream))) {
            fputs("invalid or overlong input row\n", stderr); fclose(stream); return 1;
        }
        uint32_t now = (uint32_t)parsed;
        while (*end) meter_byte(&meter, *end++, now);
        meter_byte(&meter, '\n', now);
        bool has_fix = meter_has_fix(&meter, now);
        printf("%" PRIu32 ",%d,", now, (int)has_fix);
        if (has_fix) printf("%" PRId32 ",%" PRId32, meter.latitude_e6, meter.longitude_e6);
        else putchar(',');
        putchar(',');
        if (meter_has_speed(&meter, now)) printf("%u", (unsigned)meter.speed_x10);
        printf(",%" PRIu32 "\n", meter.metres);
    }
    int error = ferror(stream);
    fclose(stream);
    return error ? 1 : 0;
}
