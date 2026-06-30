    .syntax unified
    .cpu cortex-m4
    .thumb

    .global Reset_Handler
    .global Default_Handler
    .global _estack

    .extern main
    .extern _sdata
    .extern _edata
    .extern _etext
    .extern _sbss
    .extern _ebss

    // External ISRs
    .extern SysTick_Handler
    .extern PendSV_Handler

    .section .isr_vector, "a", %progbits
    .type g_pfnVectors, %object
    .size g_pfnVectors, .-g_pfnVectors
g_pfnVectors:
    .word _estack
    .word Reset_Handler
    .word Default_Handler // NMI
    .word Default_Handler // HardFault
    .word Default_Handler // MemManage
    .word Default_Handler // BusFault
    .word Default_Handler // UsageFault
    .word 0
    .word 0
    .word 0
    .word 0
    .word Default_Handler // SVCall
    .word Default_Handler // Debug Monitor
    .word 0
    .word PendSV_Handler  // PendSV
    .word SysTick_Handler // SysTick

    .section .text.Reset_Handler
    .weak Reset_Handler
    .type Reset_Handler, %function
Reset_Handler:
    ldr sp, =_estack

    // Copy data section
    ldr r0, =_sdata
    ldr r1, =_edata
    ldr r2, =_etext
    b .L_check_data
.L_copy_data:
    ldr r3, [r2], #4
    str r3, [r0], #4
.L_check_data:
    cmp r0, r1
    bcc .L_copy_data

    // Clear bss section
    ldr r0, =_sbss
    ldr r1, =_ebss
    movs r2, #0
    b .L_check_bss
.L_clear_bss:
    str r2, [r0], #4
.L_check_bss:
    cmp r0, r1
    bcc .L_clear_bss

    // Call main
    bl main
    b .

    .section .text.Default_Handler
    .weak Default_Handler
    .type Default_Handler, %function
Default_Handler:
    b .
