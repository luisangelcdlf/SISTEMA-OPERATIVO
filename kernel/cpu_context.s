.syntax unified
.cpu cortex-m3
.thumb

.global PendSV_Handler
.global os_launch_first_task
.extern current_task
.extern next_task
.extern _estack

.type PendSV_Handler, %function
PendSV_Handler:
    mrs r0, psp
    stmdb r0!, {r4-r11}
    ldr r1, =current_task
    ldr r1, [r1]
    str r0, [r1]
    ldr r1, =next_task
    ldr r2, [r1]
    ldr r3, =current_task
    str r2, [r3]
    ldr r0, [r2]
    ldmia r0!, {r4-r11}
    msr psp, r0
    ldr lr, =0xFFFFFFFD
    bx lr

.type os_launch_first_task, %function
os_launch_first_task:
    ldr r0, =_estack
    msr msp, r0
    ldr r1, =current_task
    ldr r1, [r1]
    ldr r0, [r1]
    ldmia r0!, {r4-r11}
    msr psp, r0
    movs r0, #2
    msr control, r0
    isb
    pop {r0-r3, r12, lr}
    pop {r1, r2}
    msr apsr_nzcvq, r2
    cpsie i
    bx r1
