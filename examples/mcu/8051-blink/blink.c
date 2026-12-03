/* AT89S52, 12 MHz crystal, classic 12T timer clock. Build with SDCC. */
#include <8052.h>
#include <stdint.h>

__sbit __at (0xA0) led;         /* P2.0, active low */
__sbit __at (0xB2) button;      /* P3.2, active low */
__sbit __at (0x90) tick_probe;  /* P1.0, toggles every overflow */
__sbit __at (0x91) body_probe;  /* P1.1, high during C ISR body */

enum { SLOW_MS = 500, FAST_MS = 125, DEBOUNCE_MS = 20 };
static uint16_t half_period = SLOW_MS;
static uint16_t remaining = SLOW_MS;
static uint8_t different_samples;
static __bit stable_down;

void timer2_isr(void) __interrupt (5) __using (1)
{
    __bit down;
    TF2 = 0;
    body_probe = 1;
    tick_probe = !tick_probe;

    if (--remaining == 0) {
        led = !led;
        remaining = half_period;
    }

    down = !button;
    if (down == stable_down) {
        different_samples = 0;
    } else if (++different_samples == DEBOUNCE_MS) {
        stable_down = down;
        different_samples = 0;
        if (down) {
            half_period = (half_period == SLOW_MS) ? FAST_MS : SLOW_MS;
            remaining = half_period;
        }
    }
    body_probe = 0;
}

void main(void)
{
    EA = 0;
    led = 1;
    button = 1;      /* release the quasi-bidirectional port for input */
    tick_probe = 0;
    body_probe = 0;
    T2CON = 0x00;    /* timer, auto-reload, no external trigger, stopped */
    RCAP2H = 0xFC;
    RCAP2L = 0x18;
    TH2 = RCAP2H;    /* first interval matches all subsequent intervals */
    TL2 = RCAP2L;
    ET2 = 1;
    EA = 1;
    TR2 = 1;
    for (;;) { }
}
