#include <stdint.h>
#define RCC_APB2ENR (*((volatile uint32_t *)0x40021018))
#define GPIOA_CRL   (*((volatile uint32_t *)0x40010800))
#define GPIOA_ODR   (*((volatile uint32_t *)0x4001080C))
#define GPIOB_CRH   (*((volatile uint32_t *)0x40010C04))
#define GPIOB_IDR   (*((volatile uint32_t *)0x40010C08))
#define GPIOB_ODR   (*((volatile uint32_t *)0x40010C0C))

void gpio_init(void) {
    RCC_APB2ENR |= (1U << 2) | (1U << 3);
    GPIOA_CRL &= ~0x00000FFFU;
    GPIOA_CRL |=  0x00000222U;
    GPIOB_CRH &= ~(0xFU << 16);
    GPIOB_CRH |=  (0x8U << 16);
    GPIOB_ODR |=  (1U << 12);
}

void led_toggle(uint8_t pin) { GPIOA_ODR ^= (1U << pin); }
void led_set(uint8_t pin, uint8_t on) {
    if (on) GPIOA_ODR |= (1U << pin);
    else    GPIOA_ODR &= ~(1U << pin);
}
uint8_t button_pressed(void) { return ((GPIOB_IDR & (1U << 12)) == 0) ? 1 : 0; }
