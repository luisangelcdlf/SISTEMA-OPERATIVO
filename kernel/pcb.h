#ifndef PCB_H
#define PCB_H
#include "../inc/os_api.h"

typedef struct {
    uint32_t *sp;
    uint32_t id;
    char name[12];
    task_state_t state;
    uint32_t priority;
    uint32_t sleep_until;
    uint32_t cpu_ticks;
    uint32_t wait_ticks;
    uint32_t last_ready_tick;
    uint32_t last_response_ms;
    uint32_t *stack_base;
    uint32_t stack_words;
    uint8_t  dynamic_stack;
} pcb_t;

extern pcb_t task_table[MAX_TASKS];
extern pcb_t *current_task;
extern pcb_t *next_task;
void os_launch_first_task(void);
#endif
