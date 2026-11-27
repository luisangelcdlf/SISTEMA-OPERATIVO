# 67_OS — Kernel Didáctico Bare-Metal para ARM Cortex-M3 (STM32F103C8T6)

## Características principales

* **Multitarea apropiativa:** Soporte para hasta `MAX_TASKS = 6` tareas (`id = 0` reservado para `idle`), con cambio de contexto diferido vía `PendSV` y temporización base de `1 ms` con `SysTick` (a 8 MHz).
* **Planificadores intercambiables en caliente:**
  * **Round Robin (`SCHED_ROUND_ROBIN`):** Turnos circulares con quantum configurable (por defecto `5 ms`).
  * **Prioridades expropiativo (`SCHED_PRIORITY`):** Selección por urgencia (menor valor numérico = mayor prioridad).
* **Sincronización sin espera activa:** Semáforos contadores (`sem_init`, `sem_wait`, `sem_signal`) protegidos mediante enmascaramiento de interrupciones (`cpsid i` / `cpsie i`) aplicados al esquema Productor–Consumidor.
* **Gestor de memoria dinámica (`heap.c`):** Asignador *First-Fit* sobre un bloque estático de `4096 bytes` alineado a 8 bytes, con división de bloques (*splitting*) en `os_malloc()` y fusión de bloques libres contiguos (*coalescing*) en `os_free()`.
* **Protección de pila:** Verificación de desbordamiento mediante canario estático (`0xDEADBEEF`) al fondo de la pila de cada tarea.
* **Shell interactiva por UART (`USART1`):** Inspección de métricas en tiempo real (`CPU(ms)`, `ESPERA(ms)`, `RESP(ms)`), control de tareas, memoria y planificador.

---

## Arquitectura y módulos del proyecto

```text
67_OS/
├── inc/
│   └── os_api.h         # API pública, tipos de datos, estados de tarea y constantes
├── kernel/
│   ├── pcb.h            # Definición del Bloque de Control de Proceso (PCB)
│   ├── syscalls.c       # Creación/terminación de tareas, os_sleep, os_yield y arranque
│   ├── scheduler.c      # SysTick_Handler (1 ms) y algoritmos Round Robin / Prioridades
│   └── cpu_context.s    # PendSV_Handler en ensamblador (guardado/restauración de R4-R11 y PSP)
├── sync/
│   └── semaphore.c      # Implementación de semáforos contadores (sem_wait / sem_signal)
├── mm/
│   └── heap.c           # Asignador dinámico de 4096 B con splitting y coalescing
├── drivers/
│   ├── gpio.c           # Control bare-metal de LEDs (PA0-PA2) y botón pull-up (PB12)
│   └── uart.c           # Driver bare-metal de USART1 (PA9 TX / PA10 RX)
├── shell/
│   └── shell.c          # Intérprete de comandos UART y tarea dinámica de prueba (dyn_task)
├── startup.c            # Tabla de vectores, inicialización de .data/.bss y Reset_Handler
└── main.c               # Inicialización del sistema y tareas base (led_rojo, productor, consumidor, shell)

Conexiones de hardware (STM32F103C8T6)
Pin STM32      Dirección               Función en 67_OS
PA0            Salida Push-Pull        LED 0: Indicador de sistema activo (led_rojo) / parpadeo rápido en dyn_task
PA1            Salida Push-Pull        LED 1: Actividad de la tarea productor
PA2            Salida Push-Pull        LED 2: Actividad de la tarea consumidor
PB12           Entrada Pull-Up         Botón físico (activo en bajo) para disparar evento de producción por hardware
PA9 / PA10     USART1 TX / RX          Comunicación serial con adaptador USB-TTL (9600 8N1)
SWDIO / SWCLK  Depuración SWD          Programación en Flash mediante ST-Link V2



Tareas del sistema
Al arrancar el kernel se crean las siguientes tareas:
idle (ID 0, Prio 255): Tarea protegida de respaldo; ejecuta wfi cuando no hay tareas listas.
led_rojo (ID 1, Prio 2): Enciende PA0 y ejecuta ciclos periódicos con os_sleep(500).
productor (ID 2, Prio 1): Sondea el botón PB12 cada 100 ms; al detectarlo enciende PA1 por 400 ms y libera sem_evento con sem_signal().
consumidor (ID 3, Prio 1): Espera en sem_wait(&sem_evento) en estado BLOCKED; al despertar enciende PA2 por 400 ms y consume el evento.
uart_shell (ID 4, Prio 3): Atiende la terminal serial de forma no bloqueante cada 10 ms.
dyn_task (ID 5, Prio 2 — bajo demanda): Se crea con run reservando 256 B desde el heap y hace parpadear PA0 cada 150 ms.

Requisitos, compilación y carga
Herramientas necesarias
gcc-arm-none-eabi
openocd
make
picocom (o minicom / screen)

Compilación y flasheo
# Compilar el binario del kernel
make

# Grabar en la memoria Flash mediante ST-Link V2
sudo make flash

# Abrir consola serial (USART1 configurado a 9600 baudios)
sudo picocom -b 9600 /dev/ttyUSB0


Comandos disponibles en la Shell
Comando           Descripción
help              Muestra la lista de comandos soportados por la shell.
ps                Muestra la tabla de PCBs (ID, NOMBRE, ESTADO, PRIO, CPU(ms), ESPERA(ms), RESP(ms) y estado del canario STACK).
sched rr [ms]     Activa el planificador Round Robin con el quantum indicado (por defecto 5 ms).
sched prio        Activa el planificador expropiativo por prioridades.
trigger           Envía una señal al semáforo (sem_signal) desde software para despertar al consumidor.
mem               Muestra el estado actual del heap (Total, Usado, Libre y cantidad de Bloques).
run               Reserva pila dinámica con os_malloc() y crea la tarea dyn_task.
kill <id>         Termina la tarea indicada (excepto ID 0) y libera su pila dinámica con os_free().
uptime            Muestra el tiempo transcurrido desde el arranque del sistema en milisegundos.