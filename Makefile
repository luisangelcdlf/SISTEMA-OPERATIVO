CC = arm-none-eabi-gcc
OBJCOPY = arm-none-eabi-objcopy
CFLAGS = -mcpu=cortex-m3 -mthumb -O0 -Wall -g -Iinc -Ikernel
LDFLAGS = -T stm32f103.ld -nostdlib -Wl,-Map=kernel.map
SRCS = main.c startup.c kernel/cpu_context.s kernel/syscalls.c sched/scheduler.c mem/heap.c sync/semaphore.c drivers/gpio.c drivers/uart.c shell/shell.c
OBJS = $(SRCS:.c=.o)
OBJS := $(OBJS:.s=.o)

all: kernel.bin

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

%.o: %.s
	$(CC) $(CFLAGS) -c $< -o $@

kernel.elf: $(OBJS)
	$(CC) $(CFLAGS) $(LDFLAGS) $^ -o $@

kernel.bin: kernel.elf
	$(OBJCOPY) -O binary $< $@

flash: kernel.bin
	openocd -f interface/stlink.cfg -f target/stm32f1x.cfg -c "program kernel.bin verify reset exit 0x08000000"

clean:
	rm -f $(OBJS) kernel.elf kernel.bin kernel.map
