#include "meter.h"

static bool digit(char c) { return c >= '0' && c <= '9'; }
static bool same(const char *a, const char *b)
{
    while (*a && *a == *b) { ++a; ++b; }
    return *a == *b;
}

static int hex_value(char c)
{
    if (digit(c)) return c - '0';
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    return -1;
}

bool meter_has_fix(const Meter *m, uint32_t now)
{
    return m->fix && now - m->fix_ms <= FIX_TTL_MS;
}

bool meter_has_speed(const Meter *m, uint32_t now)
{
    return meter_has_fix(m, now) && m->speed && now - m->speed_ms <= SPEED_TTL_MS;
}

/* Latitude uses ddmm.m..., longitude dddmm.m... . Keep five minute decimals. */
static bool coordinate(const char *s, const char *hemisphere, bool lat, int32_t *value)
{
    unsigned degrees = 0, minutes = 0, scale = 10000;
    unsigned width = lat ? 2 : 3;
    unsigned limit = lat ? 90 : 180;
    for (unsigned i = 0; i < width; ++i) {
        if (!digit(*s)) return false;
        degrees = degrees * 10u + (unsigned)(*s++ - '0');
    }
    if (!digit(s[0]) || !digit(s[1])) return false;
    minutes = (unsigned)((s[0] - '0') * 10 + s[1] - '0') * 100000u;
    s += 2;
    bool nonzero = minutes != 0;
    if (*s == '.') {
        ++s;
        if (!digit(*s)) return false;
        while (digit(*s)) {
            unsigned d = (unsigned)(*s++ - '0');
            nonzero |= d != 0;
            minutes += d * scale;
            scale /= 10u;
        }
    }
    if (*s || minutes >= 6000000u || degrees > limit || (degrees == limit && nonzero)) return false;
    if (!*hemisphere || hemisphere[1]) return false;
    bool negative = *hemisphere == (lat ? 'S' : 'W');
    if (!negative && *hemisphere != (lat ? 'N' : 'E')) return false;
    int32_t absolute = (int32_t)(degrees * 1000000u + (minutes + 3u) / 6u);
    *value = negative ? -absolute : absolute;
    return true;
}

/* Accept 0..200.0 km/h, truncated to tenths. */
static bool speed_field(const char *s, uint16_t *value)
{
    if (!digit(*s)) return false;
    unsigned whole = 0, tenths = 0;
    while (digit(*s)) {
        whole = whole * 10u + (unsigned)(*s++ - '0');
        if (whole > 200) return false;
    }
    if (*s == '.') {
        ++s;
        if (!digit(*s)) return false;
        tenths = (unsigned)(*s - '0');
        while (digit(*s)) {
            if (whole == 200 && *s != '0') return false;
            ++s;
        }
    }
    if (*s) return false;
    *value = (uint16_t)(whole * 10u + tenths);
    return true;
}

static bool sentence(Meter *m, uint32_t now)
{
    char *start = m->line + 1;
    char *checksum = start;
    unsigned xor_sum = 0;
    while (*checksum && *checksum != '*') xor_sum ^= (unsigned char)*checksum++;
    if (*checksum != '*' || hex_value(checksum[1]) < 0 || hex_value(checksum[2]) < 0
        || checksum[3] || xor_sum != (unsigned)(16 * hex_value(checksum[1]) + hex_value(checksum[2]))) return false;
    *checksum = '\0';
    char *field[20];
    field[0] = start;
    size_t n = 1;
    for (char *p = start; *p; ++p) {
        if (*p == ',') {
            if (n == sizeof field / sizeof field[0]) return false;
            *p = '\0';
            field[n++] = p + 1;
        }
    }
    if (!(start[0] >= 'A' && start[0] <= 'Z' && start[1] >= 'A' && start[1] <= 'Z')) return false;
    if (same(start + 2, "GGA") && n >= 7) {
        int32_t lat, lon;
        bool previously_valid = meter_has_fix(m, now);
        m->fix = field[6][0] >= '1' && field[6][0] <= '8' && !field[6][1]
            && coordinate(field[2], field[3], true, &lat) && coordinate(field[4], field[5], false, &lon);
        if (!previously_valid || !m->fix) m->speed = false;
        if (m->fix) {
            m->latitude_e6 = lat;
            m->longitude_e6 = lon;
        }
        m->fix_ms = now;
        return true;
    }
    if (same(start + 2, "VTG") && n >= 9) {
        uint16_t current = 0;
        bool was_valid = meter_has_speed(m, now);
        bool valid = meter_has_fix(m, now) && same(field[8], "K")
            && (n < 10 || !same(field[9], "N")) && speed_field(field[7], &current);
        if (valid && was_valid && m->speed_x10 > 5) {
            /* Hold the previous sample until the new one, preserving sub-metre distance. */
            m->remainder += (now - m->speed_ms) * m->speed_x10;
            m->metres += m->remainder / 36000u;
            m->remainder %= 36000u;
        }
        m->speed = valid;
        m->speed_x10 = current;
        m->speed_ms = now;
        return true;
    }
    return false;
}

bool meter_byte(Meter *m, char byte, uint32_t now)
{
    if (byte == '$') { m->used = 1; m->line[0] = byte; return false; }
    if (!m->used) return false;
    if (byte == '\r' || byte == '\n') {
        m->line[m->used] = '\0';
        m->used = 0;
        return sentence(m, now);
    }
    if ((unsigned char)byte < 32 || (unsigned char)byte > 126 || m->used >= sizeof m->line - 1) {
        m->used = 0;
        return false;
    }
    m->line[m->used++] = byte;
    return false;
}
