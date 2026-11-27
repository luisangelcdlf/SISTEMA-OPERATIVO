#ifndef OS_API_H
#define OS_API_H
#include <stdint.h>
#include <stddef.h>

#define MAX_TASKS    6
#define STACK_CANARY 0xDEADBEEFU

typedef enum { TASK_NEW = 0, TASK_READY, TASK_RUNNING, TASK_BLOCKED, TASK_TERMINATED } task_state_t;
typedef enum { SCHED_ROUND_ROBIN = 0, SCHED_PRIORITY = 1 } sched_algo_t;
typedef struct { int32_t count; uint32_t waiting_task_id; } os_sem_t;

void os_init(void);
int  os_create_task(const char *name, void (*entry)(void), uint32_t priority, uint32_t *stack, uint32_t stack_words);
void os_start(void);
void os_sleep(uint32_t ms);
void os_yield(void);
int  os_kill(uint32_t id);
uint32_t os_get_uptime(void);
void os_set_scheduler(sched_algo_t algo, uint32_t quantum_ms);
sched_algo_t os_get_scheduler(void);

void sem_init(os_sem_t *sem, int32_t initial_count);
void sem_wait(os_sem_t *sem);
void sem_signal(os_sem_t *sem);

void  heap_init(void);
void *os_malloc(size_t size);
void  os_free(void *ptr);
void  heap_get_stats(uint32_t *total, uint32_t *used, uint32_t *free_bytes, uint32_t *blocks);
#endif
