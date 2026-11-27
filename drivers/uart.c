#include <stdint.h>
#define RCC_APB2ENR (*((volatile uint32_t *)0x40021018))
#define GPIOA_CRH   (*((volatile uint32_t *)0x40010804))
#define USART1_SR   (*((volatile uint32_t *)0x40013800))
#define USART1_DR   (*((volatile uint32_t *)0x40013804))
#define USART1_BRR  (*((volatile uint32_t *)0x40013808))
#define USART1_CR1  (*((volatile uint32_t *)0x4001380C))

void uart_init(void) {
    RCC_APB2ENR |= (1U << 14) | (1U << 2);
    GPIOA_CRH &= ~(0xFFU << 4);
    GPIOA_CRH |=  (0x4BU << 4);
    USART1_BRR = 0x341;
    USART1_CR1 = (1U << 13) | (1U << 3) | (1U << 2);
}

void uart_putc(char c) {
    while (!(USART1_SR & (1U << 7)));
    USART1_DR = (uint8_t)c;
}

void uart_print(const char *str) { while (*str) uart_putc(*str++); }

void uart_print_uint(uint32_t val) {
    char buf[12];
    int i = 0;
    if (val == 0) { uart_putc('0'); return; }
    while (val > 0) { buf[i++] = '0' + (val % 10); val /= 10; }
    while (i > 0) { uart_putc(buf[--i]); }
}

int uart_read_nonblock(char *out) {
    if (USART1_SR & (1U << 5)) { *out = (char)(USART1_DR & 0xFF); return 1; }
    return 0;
}
