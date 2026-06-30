    .syntax unified
    .cpu cortex-m4
    .thumb

    .global port_start_first_task
    .global PendSV_Handler
    
    .extern port_current_task_sp
    .extern port_context_switch

    .section .text
    .align 4

// ---------------------------------------------------------
// void port_start_first_task(void)
// Starts the first task by loading its context from PSP
// ---------------------------------------------------------
.type port_start_first_task, %function
port_start_first_task:
    // Load address of port_current_task_sp
    ldr r0, =port_current_task_sp
    // Load the actual stack pointer value from the variable
    ldr r0, [r0]
    
    // Cortex-M requires the stack to be 8-byte aligned at boundaries,
    // but here we just restore the PSP.
    
    // Pop r4-r11 from the new task's stack (software saved registers)
    ldmia r0!, {r4-r11}
    
    // Set the Process Stack Pointer (PSP)
    msr psp, r0
    
    // Ensure we use PSP for thread mode (CONTROL bit 1 = 1)
    movs r1, #2
    msr control, r1
    isb
    
    // Simulate exception return to pop the rest of the registers
    // The hardware will pop r0-r3, r12, lr, pc, xpsr
    // Since we are not actually returning from an exception, we just
    // pop them manually.
    
    // Actually, normally port_start_first_task just manually pops the exception frame
    // because we are in Thread mode right now, not Handler mode!
    // Hardware frame has 8 words: r0, r1, r2, r3, r12, lr, pc, xpsr
    
    // Pop r0-r3, r12
    ldmia r0!, {r1-r5}
    // r1=r0, r2=r1, r3=r2, r4=r3, r5=r12
    
    // Pop lr (which is the task return address, usually 0xFFFFFFFD)
    ldmia r0!, {r6}
    
    // Pop PC (the task entry point)
    ldmia r0!, {r7}
    
    // Pop xpsr (discard it as we are already in thread mode and can't easily write it)
    ldmia r0!, {r8}
    
    // Move PSP past the popped frame
    msr psp, r0
    
    // Move arguments to correct registers
    mov r0, r1
    mov r1, r2
    mov r2, r3
    mov r3, r4
    mov r12, r5
    mov lr, r6
    
    // Jump to the task function (PC)
    bx r7

// ---------------------------------------------------------
// void PendSV_Handler(void)
// Performs the actual context switch
// ---------------------------------------------------------
.type PendSV_Handler, %function
PendSV_Handler:
    mrs r0, psp
    isb

    // Save r4-r11 on the current task's stack
    stmdb r0!, {r4-r11}
    
    // Save current stack pointer to port_current_task_sp
    ldr r1, =port_current_task_sp
    str r0, [r1]

    // Push lr (EXC_RETURN) to main stack so we can call a C function
    push {lr}
    
    // Call C function to select next task
    bl port_context_switch
    
    // Pop lr (EXC_RETURN)
    pop {lr}
    
    // Load new stack pointer from port_current_task_sp
    ldr r1, =port_current_task_sp
    ldr r0, [r1]
    
    // Restore r4-r11 for the new task
    ldmia r0!, {r4-r11}
    
    // Update PSP
    msr psp, r0
    isb

    // Return from exception
    bx lr

    .end
