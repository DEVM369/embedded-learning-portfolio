#include "platform.h"

#define REG(base, off) (*(volatile uint32_t *)((base) + (off)))
#define RCC  0x40023800u
#define A    0x40020000u
#define B    0x40020400u
#define C    0x40020800u
#define SPI1 0x40013000u
#define UART1 0x40011000u
#define UART2 0x40004400u

static volatile uint32_t ticks;
static volatile uint16_t head, tail;
static volatile bool lost;
static volatile uint8_t bytes[512];

static void config_pin(uint32_t base, unsigned pin, unsigned mode, unsigned alt)
{
    unsigned shift = 2u * pin;
    REG(base, 0) = (REG(base, 0) & ~(3u << shift)) | mode << shift;
    if (mode == 2) {
        unsigned afr = 0x20u + 4u * (pin / 8u);
        shift = 4u * (pin % 8u);
        REG(base, afr) = (REG(base, afr) & ~(15u << shift)) | alt << shift;
    }
}

static void gpio_write(uint32_t port, unsigned pin, bool high)
{
    REG(port, 0x18u) = 1u << (high ? pin : pin + 16u);
}

void hardware_init(void)
{
    /* Reset clock tree: HSI 16 MHz, APB1 and APB2 undivided. */
    REG(RCC, 0x30u) |= 7u;
    (void)REG(RCC, 0x30u);
    gpio_write(B, 14, true);
    config_pin(B, 14, 1, 0); /* self-hold on the original PCB */
    gpio_write(B, 0, true);
    config_pin(B, 0, 1, 0);
    config_pin(B, 1, 1, 0);
    config_pin(A, 4, 1, 0);
    config_pin(A, 6, 1, 0);
    config_pin(A, 5, 2, 5);
    config_pin(A, 7, 2, 5);
    config_pin(A, 3, 2, 7);
    config_pin(A, 9, 2, 7);
    config_pin(C, 0, 0, 0);
    REG(C, 0x0cu) = (REG(C, 0x0cu) & ~3u) | 1u; /* KEY1 active low */
    REG(RCC, 0x40u) |= 1u << 17;
    REG(RCC, 0x44u) |= (1u << 12) | (1u << 4);
    (void)REG(RCC, 0x44u);
    REG(SPI1, 0u) = (1u << 9) | (1u << 8) | (1u << 6) | (1u << 2); /* master, mode 0, /2 */
    REG(UART1, 8u) = 139u;  /* 115200 baud */
    REG(UART1, 12u) = (1u << 13) | (1u << 3);
    REG(UART2, 8u) = 1667u; /* 9600 baud */
    REG(UART2, 12u) = (1u << 13) | (1u << 5) | (1u << 2);
    REG(0xe000e100u, 4u) = 1u << (38u - 32u); /* NVIC IRQ38 */
    REG(0xe000e010u, 4u) = 15999u;
    REG(0xe000e010u, 8u) = 0u;
    REG(0xe000e010u, 0u) = 7u;
}

void SysTick_Handler(void) { ++ticks; }
uint32_t milliseconds(void) { return ticks; }
void delay_ms(uint32_t interval)
{
    uint32_t start = ticks;
    while (ticks - start < interval) { }
}
bool page_button(void) { return !(REG(C, 0x10u) & 1u); }

void USART2_IRQHandler(void)
{
    uint32_t sr = REG(UART2, 0u);
    uint8_t byte = (uint8_t)REG(UART2, 4u); /* SR then DR clears errors */
    if (sr & 15u) { lost = true; return; }
    if (!(sr & (1u << 5))) return;
    uint16_t next = (uint16_t)((head + 1u) % sizeof bytes);
    if (next == tail) { lost = true; return; }
    bytes[head] = byte;
    head = next;
}

int gps_next(void)
{
    int result = -1;
    __asm__ volatile ("cpsid i" ::: "memory");
    if (lost) {
        tail = head;
        lost = false;
        result = -2;
    } else if (tail != head) {
        result = bytes[tail];
        tail = (uint16_t)((tail + 1u) % sizeof bytes);
    }
    __asm__ volatile ("cpsie i" ::: "memory");
    return result;
}

void debug_text(const char *text)
{
    while (*text) {
        while (!(REG(UART1, 0u) & (1u << 7))) { }
        REG(UART1, 4u) = (uint8_t)*text++;
    }
}

void lcd_select(bool active) { gpio_write(B, 0, !active); }
void lcd_command_mode(bool command) { gpio_write(A, 4, !command); }
void lcd_reset(bool active) { gpio_write(A, 6, !active); }
void lcd_backlight(void) { gpio_write(B, 1, true); }
void lcd_send(uint8_t value)
{
    while (!(REG(SPI1, 8u) & 2u)) { }
    *(volatile uint8_t *)(SPI1 + 12u) = value;
    while (!(REG(SPI1, 8u) & 1u)) { }
    (void)*(volatile uint8_t *)(SPI1 + 12u);
    while (REG(SPI1, 8u) & (1u << 7)) { }
}
