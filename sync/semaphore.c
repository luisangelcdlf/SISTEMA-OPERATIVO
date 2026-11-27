#include "../kernel/pcb.h"
extern volatile uint32_t system_ticks;

void sem_init(os_sem_t *sem, int32_t initial_count) {
    sem->count = initial_count;
    sem->waiting_task_id = 0xFFFFFFFFU;
}

void sem_wait(os_sem_t *sem) {
    while (1) {
        __asm volatile ("cpsid i");
        if (sem->count > 0) { sem->count--; __asm volatile ("cpsie i"); return; }
        sem->waiting_task_id = current_task->id;
        current_task->sleep_until = 0;
        current_task->state = TASK_BLOCKED;
        __asm volatile ("cpsie i");
        os_yield();
    }
}

void sem_signal(os_sem_t *sem) {
    __asm volatile ("cpsid i");
    sem->count++;
    uint32_t wid = sem->waiting_task_id;
    if (wid < MAX_TASKS && task_table[wid].state == TASK_BLOCKED) {
        task_table[wid].state = TASK_READY;
        task_table[wid].last_ready_tick = system_ticks;
        sem->waiting_task_id = 0xFFFFFFFFU;
    }
    __asm volatile ("cpsie i");
}
