#include "pcb.h"
#define SCB_ICSR  (*((volatile uint32_t *)0xE000ED04))
#define SCB_SHPR3 (*((volatile uint32_t *)0xE000ED20))

pcb_t task_table[MAX_TASKS];
pcb_t *current_task = 0;
pcb_t *next_task = 0;
static uint32_t idle_stack[64];
extern volatile uint32_t system_ticks;
extern void os_systick_init(void);

static void copy_name(char *dst, const char *src) {
    int i = 0;
    while (src[i] && i < 11) { dst[i] = src[i]; i++; }
    dst[i] = '\0';
}

static void os_task_exit(void) {
    if (current_task) os_kill(current_task->id);
    while (1);
}

static void idle_task(void) {
    while (1) { __asm volatile ("wfi"); }
}

void os_init(void) {
    for (int i = 0; i < MAX_TASKS; i++) {
        task_table[i].state = TASK_TERMINATED;
        task_table[i].id = i;
        task_table[i].dynamic_stack = 0;
    }
    heap_init();
    os_create_task("idle       ", idle_task, 255, idle_stack, 64);
}

int os_create_task(const char *name, void (*entry)(void), uint32_t priority, uint32_t *stack, uint32_t stack_words) {
    __asm volatile ("cpsid i");
    int slot = -1;
    for (int i = 0; i < MAX_TASKS; i++) {
        if (task_table[i].state == TASK_TERMINATED) { slot = i; break; }
    }
    if (slot < 0 || stack_words < 32) { __asm volatile ("cpsie i"); return -1; }

    pcb_t *t = &task_table[slot];
    t->id = (uint32_t)slot;
    copy_name(t->name, name);
    t->state = TASK_NEW;
    t->priority = priority;
    t->sleep_until = 0;
    t->cpu_ticks = 0;
    t->wait_ticks = 0;
    t->last_ready_tick = system_ticks;
    t->last_response_ms = 0;
    t->stack_base = stack;
    t->stack_words = stack_words;
    stack[0] = STACK_CANARY;

    uint32_t *top = &stack[stack_words];
    *(--top) = 0x01000000U;
    *(--top) = ((uint32_t)entry) | 1U;
    *(--top) = ((uint32_t)os_task_exit) | 1U;
    for (int r = 0; r < 13; r++) { *(--top) = 0; }

    t->sp = top;
    t->state = TASK_READY;
    __asm volatile ("cpsie i");
    return slot;
}

void os_start(void) {
    SCB_SHPR3 |= (0xFFU << 16);
    current_task = &task_table[0];
    for (int i = 1; i < MAX_TASKS; i++) {
        if (task_table[i].state == TASK_READY) { current_task = &task_table[i]; break; }
    }
    current_task->state = TASK_RUNNING;
    current_task->last_response_ms = 0;
    next_task = current_task;
    os_systick_init();
    os_launch_first_task();
}

void os_yield(void) { SCB_ICSR |= (1U << 28); }

void os_sleep(uint32_t ms) {
    __asm volatile ("cpsid i");
    current_task->sleep_until = system_ticks + ms;
    current_task->state = TASK_BLOCKED;
    __asm volatile ("cpsie i");
    os_yield();
}

int os_kill(uint32_t id) {
    if (id == 0 || id >= MAX_TASKS) return -1;
    __asm volatile ("cpsid i");
    if (task_table[id].state == TASK_TERMINATED) { __asm volatile ("cpsie i"); return -1; }
    task_table[id].state = TASK_TERMINATED;
    if (task_table[id].dynamic_stack && task_table[id].stack_base) {
        os_free(task_table[id].stack_base);
        task_table[id].dynamic_stack = 0;
    }
    int is_self = (current_task && current_task->id == id);
    __asm volatile ("cpsie i");
    if (is_self) os_yield();
    return 0;
}

uint32_t os_get_uptime(void) { return system_ticks; }
