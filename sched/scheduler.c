#include "../kernel/pcb.h"
#define SYSTICK_CTRL (*((volatile uint32_t *)0xE000E010))
#define SYSTICK_LOAD (*((volatile uint32_t *)0xE000E014))
#define SYSTICK_VAL  (*((volatile uint32_t *)0xE000E018))
#define SCB_ICSR     (*((volatile uint32_t *)0xE000ED04))

volatile uint32_t system_ticks = 0;
static sched_algo_t active_algo = SCHED_ROUND_ROBIN;
static uint32_t rr_quantum = 5, quantum_counter = 0, rr_cursor = 1;

void os_systick_init(void) {
    SYSTICK_LOAD = 8000 - 1;
    SYSTICK_VAL = 0;
    SYSTICK_CTRL = 7;
}

void os_set_scheduler(sched_algo_t algo, uint32_t quantum_ms) {
    active_algo = algo;
    if (quantum_ms > 0) rr_quantum = quantum_ms;
    quantum_counter = 0;
}

sched_algo_t os_get_scheduler(void) { return active_algo; }

static pcb_t *pick_next_task(void) {
    if (active_algo == SCHED_PRIORITY) {
        pcb_t *best = &task_table[0];
        for (int i = 1; i < MAX_TASKS; i++) {
            if (task_table[i].state == TASK_READY || task_table[i].state == TASK_RUNNING) {
                if (task_table[i].priority < best->priority) best = &task_table[i];
            }
        }
        return best;
    } else {
        for (int offset = 0; offset < (MAX_TASKS - 1); offset++) {
            uint32_t idx = ((rr_cursor - 1 + offset) % (MAX_TASKS - 1)) + 1;
            if (task_table[idx].state == TASK_READY || task_table[idx].state == TASK_RUNNING) {
                rr_cursor = (idx % (MAX_TASKS - 1)) + 1;
                return &task_table[idx];
            }
        }
        return &task_table[0];
    }
}

void SysTick_Handler(void) {
    system_ticks++;
    if (current_task) current_task->cpu_ticks++;

    for (int i = 1; i < MAX_TASKS; i++) {
        if (task_table[i].state == TASK_READY) {
            task_table[i].wait_ticks++;
        } else if (task_table[i].state == TASK_BLOCKED && task_table[i].sleep_until > 0) {
            if (system_ticks >= task_table[i].sleep_until) {
                task_table[i].sleep_until = 0;
                task_table[i].state = TASK_READY;
                task_table[i].last_ready_tick = system_ticks;
            }
        }
    }

    quantum_counter++;
    int need_switch = (current_task->state != TASK_RUNNING) ||
                      (active_algo == SCHED_PRIORITY) ||
                      (quantum_counter >= rr_quantum);
    if (need_switch) {
        quantum_counter = 0;
        pcb_t *chosen = pick_next_task();
        if (chosen != current_task) {
            if (current_task->state == TASK_RUNNING) {
                current_task->state = TASK_READY;
                current_task->last_ready_tick = system_ticks;
            }
            chosen->state = TASK_RUNNING;
            chosen->last_response_ms = system_ticks - chosen->last_ready_tick;
            next_task = chosen;
            SCB_ICSR |= (1U << 28);
        }
    }
}
