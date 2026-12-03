#include "board.h"
#include "stm32f1xx.h"

static void uart_init(uint32_t pclk)
{
    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN | RCC_APB2ENR_USART1EN;
    (void)RCC->APB2ENR;
    /* PA9 USART1_TX: alternate-function push-pull, 2 MHz. */
    GPIOA->CRH = (GPIOA->CRH & ~(0xfu << 4)) | (0xau << 4);
    USART1->BRR = (pclk + 57600u) / 115200u;
    USART1->CR1 = USART_CR1_TE | USART_CR1_UE;
}

static void uart_char(char c)
{
    while (!(USART1->SR & USART_SR_TXE)) { }
    USART1->DR = (uint8_t)c;
}

void log_text(const char *text)
{
    while (*text) { uart_char(*text++); }
}

void log_uint(uint32_t value)
{
    char reversed[10];
    unsigned count = 0;
    do {
        reversed[count++] = (char)('0' + value % 10u);
        value /= 10u;
    } while (value);
    while (count) { uart_char(reversed[--count]); }
}

void log_hex(uint32_t value, unsigned digits)
{
    const char hex[] = "0123456789ABCDEF";
    while (digits) {
        digits--;
        uart_char(hex[(value >> (digits * 4u)) & 15u]);
    }
}

_Noreturn void stop_with_error(const char *reason)
{
    log_text("ERROR ");
    log_text(reason);
    log_text("\r\n");
    for (;;) { __WFI(); }
}

void board_init(void)
{
    /* Establish the known reset clock before programming the PLL. */
    RCC->CR |= RCC_CR_HSION;
    while (!(RCC->CR & RCC_CR_HSIRDY)) { }
    RCC->CFGR &= ~RCC_CFGR_SW;
    while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_HSI) { }
    RCC->CR &= ~RCC_CR_PLLON;
    while (RCC->CR & RCC_CR_PLLRDY) { }
    RCC->CFGR = 0;
    uart_init(8000000u);
    RCC->CR |= RCC_CR_HSEON;
    for (unsigned wait = 1000000; !(RCC->CR & RCC_CR_HSERDY); --wait) {
        if (!wait) { stop_with_error("8 MHz HSE not ready"); }
    }
    FLASH->ACR = FLASH_ACR_PRFTBE | FLASH_ACR_LATENCY_2;
    RCC->CFGR = RCC_CFGR_PPRE1_DIV2 | RCC_CFGR_PLLSRC | RCC_CFGR_PLLMULL9;
    RCC->CR |= RCC_CR_PLLON;
    while (!(RCC->CR & RCC_CR_PLLRDY)) { }
    RCC->CFGR |= RCC_CFGR_SW_PLL;
    while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL) { }
    SystemCoreClockUpdate();
    uart_init(SystemCoreClock);
}
