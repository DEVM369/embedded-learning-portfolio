#include "display.h"
#include "platform.h"

static void command(uint8_t cmd, const uint8_t *data, size_t count)
{
    lcd_select(true);
    lcd_command_mode(true);
    lcd_send(cmd);
    lcd_command_mode(false);
    for (size_t i = 0; i < count; ++i) lcd_send(data[i]);
    lcd_select(false);
}

static void region(unsigned x, unsigned y, unsigned width, unsigned height)
{
    unsigned right = x + width - 1, bottom = y + height - 1;
    const uint8_t columns[] = {(uint8_t)(x >> 8), (uint8_t)x, (uint8_t)(right >> 8), (uint8_t)right};
    const uint8_t rows[] = {(uint8_t)(y >> 8), (uint8_t)y, (uint8_t)(bottom >> 8), (uint8_t)bottom};
    command(0x2a, columns, 4);
    command(0x2b, rows, 4);
    command(0x2c, 0, 0);
    lcd_select(true);
}

void display_init(void)
{
    lcd_reset(true);
    delay_ms(20);
    lcd_reset(false);
    delay_ms(150);
    command(0x11, 0, 0); /* sleep out */
    delay_ms(150);
    uint8_t format = 0x55, orientation = 0;
    command(0x3a, &format, 1); /* RGB565 */
    command(0x36, &orientation, 1);
    command(0x21, 0, 0);
    command(0x29, 0, 0);
    region(0, 0, 240, 320);
    for (unsigned i = 0; i < 240u * 320u; ++i) { lcd_send(0); lcd_send(0); }
    lcd_select(false);
    lcd_backlight();
}

/* Each nibble holds three pixels of one row in a 3x5 glyph. */
static unsigned glyph(char c)
{
    static const unsigned digits[] = {0x75557,0x26227,0x71747,0x71717,0x55711,
                                      0x74717,0x74757,0x71111,0x75757,0x75717};
    if (c >= '0' && c <= '9') return digits[c - '0'];
    switch (c) {
        case 'A': return 0x25755; case 'D': return 0x65556;
        case 'E': return 0x74647; case 'F': return 0x74644;
        case 'H': return 0x55755; case 'I': return 0x72227;
        case 'K': return 0x55655; case 'L': return 0x44447;
        case 'M': return 0x57755; case 'N': return 0x57775;
        case 'O': return 0x75557; case 'P': return 0x75644;
        case 'R': return 0x75655; case 'S': return 0x74717;
        case 'T': return 0x72222; case 'U': return 0x55557;
        case 'X': return 0x55255; case 'G': return 0x74557;
        case '.': return 0x00002; case '-': return 0x00700;
        default: return 0;
    }
}

static void row(unsigned y, const char *text, unsigned scale, uint16_t color)
{
    size_t len = 0;
    while (text[len]) ++len;
    region(0, y, 240, 5u * scale);
    for (unsigned py = 0; py < 5u * scale; ++py) {
        unsigned shift = 4u * (4u - py / scale);
        for (unsigned x = 0; x < 240u; ++x) {
            unsigned column = x / scale, i = column / 4u, bit = column % 4u;
            bool lit = i < len && bit < 3 && ((glyph(text[i]) >> shift) & (4u >> bit));
            uint16_t pixel = lit ? color : 0;
            lcd_send((uint8_t)(pixel >> 8)); lcd_send((uint8_t)pixel);
        }
    }
    lcd_select(false);
}

static char *number(char *p, uint32_t n)
{
    char reverse[10]; unsigned count = 0;
    do { reverse[count++] = (char)('0' + n % 10u); n /= 10u; } while (n);
    while (count) *p++ = reverse[--count];
    *p = 0;
    return p;
}

static void fixed(char *p, int32_t n, unsigned divisor)
{
    if (n < 0) { *p++ = '-'; n = -n; }
    uint32_t val = (uint32_t)n;
    p = number(p, val / divisor);
    *p++ = '.';
    for (unsigned place = divisor / 10u; place; place /= 10u)
        *p++ = (char)('0' + val / place % 10u);
    *p = 0;
}

void display_update(const Meter *m, uint32_t now, bool coordinates)
{
    bool fix = meter_has_fix(m, now), speed = meter_has_speed(m, now);
    char value[20];
    row(10, fix ? "GPS FIX" : "NO FIX", 4, fix ? 0x07e0 : 0xfd20);
    if (coordinates) {
        row(60, "LAT", 4, 0xffff);
        fixed(value, m->latitude_e6, 1000000);
        row(91, fix ? value : "-", 4, 0xffff);
        row(166, "LON", 4, 0xffff);
        fixed(value, m->longitude_e6, 1000000);
        row(195, fix ? value : "-", 4, 0xffff);
    } else {
        row(60, "SPEED KMH", 4, 0xffff);
        fixed(value, m->speed_x10, 10);
        row(91, speed ? value : "-", 4, 0xffff);
        row(166, "TRIP M", 4, 0xffff);
        number(value, m->metres);
        row(195, value, 4, 0xffff);
    }
    debug_text(fix ? "FIX " : "NOFIX ");
    if (speed) { fixed(value, m->speed_x10, 10); debug_text(value); }
    else debug_text("-");
    debug_text(" km/h ");
    number(value, m->metres);
    debug_text(value); debug_text(" m\r\n");
}
