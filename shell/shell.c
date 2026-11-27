#include "../kernel/pcb.h"
extern void uart_putc(char c);
extern void uart_print(const char *str);
extern void uart_print_uint(uint32_t val);
extern int  uart_read_nonblock(char *out);
extern void led_toggle(uint8_t pin);
extern os_sem_t sem_evento;

static int str_eq(const char *a, const char *b) {
    while (*a && *b) { if (*a++ != *b++) return 0; }
    return (*a == *b);
}
static int str_starts(const char *str, const char *prefix) {
    while (*prefix) { if (*str++ != *prefix++) return 0; }
    return 1;
}
static uint32_t parse_uint(const char *s) {
    uint32_t v = 0;
    while (*s >= '0' && *s <= '9') { v = v * 10 + (*s - '0'); s++; }
    return v;
}
static void extra_worker_task(void) {
    while (1) { led_toggle(0); os_sleep(150); }
}
static const char *state_str(task_state_t s) {
    switch (s) {
        case TASK_NEW:     return "NEW    ";
        case TASK_READY:   return "READY  ";
        case TASK_RUNNING: return "RUNNING";
        case TASK_BLOCKED: return "BLOCKED";
        default:           return "TERM   ";
    }
}

static void exec_command(const char *cmd) {
    if (str_eq(cmd, "help")) {
        uart_print("Comandos: ps | kill <id> | mem | run | uptime | sched rr [ms] | sched prio | trigger\r\n");
    } else if (str_eq(cmd, "ps")) {
        uart_print("ID | NOMBRE      | ESTADO  | PRIO | CPU(ms) | ESPERA(ms) | RESP(ms) | STACK\r\n");
        for (int i = 0; i < MAX_TASKS; i++) {
            if (task_table[i].state != TASK_TERMINATED) {
                uart_print_uint(task_table[i].id); uart_print("  | ");
                uart_print(task_table[i].name); uart_print(" | ");
                uart_print(state_str(task_table[i].state)); uart_print(" | ");
                uart_print_uint(task_table[i].priority); uart_print("    | ");
                uart_print_uint(task_table[i].cpu_ticks); uart_print("      | ");
                uart_print_uint(task_table[i].wait_ticks); uart_print("         | ");
                uart_print_uint(task_table[i].last_response_ms); uart_print("        | ");
                if (task_table[i].stack_base[0] == STACK_CANARY) uart_print("OK\r\n");
                else                                             uart_print("OVERFLOW!\r\n");
            }
        }
    } else if (str_starts(cmd, "kill ")) {
        uint32_t id = parse_uint(cmd + 5);
        if (os_kill(id) == 0) uart_print("Tarea terminada.\r\n");
        else                   uart_print("Error: ID invalido o protegido.\r\n");
    } else if (str_eq(cmd, "mem")) {
        uint32_t total, used, free_b, blocks;
        heap_get_stats(&total, &used, &free_b, &blocks);
        uart_print("Heap Total: "); uart_print_uint(total);
        uart_print(" B | Usado: "); uart_print_uint(used);
        uart_print(" B | Libre: "); uart_print_uint(free_b);
        uart_print(" B | Bloques: "); uart_print_uint(blocks); uart_print("\r\n");
    } else if (str_eq(cmd, "run")) {
        uint32_t *dyn_stack = (uint32_t *)os_malloc(64 * sizeof(uint32_t));
        if (!dyn_stack) { uart_print("Sin memoria en Heap.\r\n"); return; }
        int id = os_create_task("dyn_task   ", extra_worker_task, 2, dyn_stack, 64);
        if (id >= 0) {
            task_table[id].dynamic_stack = 1;
            uart_print("Tarea dinamica creada con ID: "); uart_print_uint((uint32_t)id); uart_print("\r\n");
        } else {
            os_free(dyn_stack); uart_print("Tabla de PCBs llena.\r\n");
        }
    } else if (str_eq(cmd, "uptime")) {
        uart_print("Uptime: "); uart_print_uint(os_get_uptime()); uart_print(" ms\r\n");
    } else if (str_eq(cmd, "sched rr")) {
        os_set_scheduler(SCHED_ROUND_ROBIN, 5);
        uart_print("Planificador: ROUND ROBIN (quantum = 5 ms)\r\n");
    } else if (str_starts(cmd, "sched rr ")) {
        uint32_t q = parse_uint(cmd + 9);
        if (q == 0) q = 5;
        os_set_scheduler(SCHED_ROUND_ROBIN, q);
        uart_print("Planificador: ROUND ROBIN (quantum = ");
        uart_print_uint(q); uart_print(" ms)\r\n");
    } else if (str_eq(cmd, "sched prio")) {
        os_set_scheduler(SCHED_PRIORITY, 5);
        uart_print("Planificador: PRIORIDADES EXPROPIATIVO\r\n");
    } else if (str_eq(cmd, "trigger")) {
        sem_signal(&sem_evento);
        uart_print("[Productor SW] Item producido -> sem_signal()\r\n");
    } else if (cmd[0] != '\0') {
        uart_print("Comando desconocido. Escribe 'help'.\r\n");
    }
}

void shell_task(void) {
    char line[32];
    int pos = 0;
    uart_print("\r\n=== 67_OS Kernel Bare-Metal Listo (escribe 'help') ===\r\n> ");
    while (1) {
        char c;
        if (uart_read_nonblock(&c)) {
            if (c == '\r' || c == '\n') {
                uart_print("\r\n"); line[pos] = '\0'; exec_command(line); pos = 0; uart_print("> ");
            } else if ((c == '\b' || c == 127) && pos > 0) {
                pos--; uart_print("\b \b");
            } else if (pos < 30 && c >= 32 && c <= 126) {
                line[pos++] = c; uart_putc(c);
            }
        } else {
            os_sleep(10);
        }
    }
}
