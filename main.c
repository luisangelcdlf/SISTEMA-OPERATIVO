#include "inc/os_api.h"
extern void gpio_init(void);
extern void uart_init(void);
extern void uart_print(const char *str);
extern void uart_print_uint(uint32_t val);
extern void led_toggle(uint8_t pin);
extern void led_set(uint8_t pin, uint8_t on);
extern uint8_t button_pressed(void);
extern void shell_task(void);

static uint32_t stack_t1[64], stack_t2[64], stack_t3[64], stack_shell[128];
os_sem_t sem_evento;

void task_led_rojo(void) {
    led_set(0, 1);
    while (1) {
        os_sleep(500);
    }
}

void task_productor(void) {
    uint8_t prev = 0;
    while (1) {
        uint8_t now = button_pressed();
        if (now && !prev) {
            led_set(1, 1);
            uart_print("\r\n[Productor HW] Item producido -> buffer = ");
            uart_print_uint((uint32_t)(sem_evento.count + 1));
            uart_print("\r\n> ");
            os_sleep(400);
            led_set(1, 0);
            sem_signal(&sem_evento);
        }
        prev = now;
        os_sleep(100);
    }
}

void task_consumidor(void) {
    while (1) {
        sem_wait(&sem_evento);
        led_set(2, 1);
        uart_print("\r\n[Consumidor] Item consumido -> buffer = ");
        uart_print_uint((uint32_t)sem_evento.count);
        uart_print("\r\n> ");
        os_sleep(400);
        led_set(2, 0);
    }
}

int main(void) {
    gpio_init(); uart_init(); os_init();
    sem_init(&sem_evento, 0);
    os_create_task("led_rojo   ", task_led_rojo,   2, stack_t1,    64);
    os_create_task("productor  ", task_productor,  1, stack_t2,    64);
    os_create_task("consumidor ", task_consumidor, 1, stack_t3,    64);
    os_create_task("uart_shell ", shell_task,      3, stack_shell, 128);
    os_start();
    while (1);
    return 0;
}
