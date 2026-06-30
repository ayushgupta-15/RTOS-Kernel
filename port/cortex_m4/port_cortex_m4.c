#include "port_cortex_m4.h"
#include "os_task.h"
#include "os_scheduler.h"
#include "os_tick.h"

// Defined in assembly
extern void port_start_first_task(void);
extern void port_trigger_pendsv(void);

// Simulated system clock and tick rate for Cortex-M4 SysTick
#define CONFIG_CPU_CLOCK_HZ    16000000
#define CONFIG_TICK_RATE_HZ    1000

// Stack frame structure matching Cortex-M hardware exception frame
typedef struct {
    // Software saved registers (saved by PendSV handler)
    uint32_t r4;
    uint32_t r5;
    uint32_t r6;
    uint32_t r7;
    uint32_t r8;
    uint32_t r9;
    uint32_t r10;
    uint32_t r11;
    
    // Hardware saved registers (saved automatically by exception entry)
    uint32_t r0;
    uint32_t r1;
    uint32_t r2;
    uint32_t r3;
    uint32_t r12;
    uint32_t lr;
    uint32_t pc;
    uint32_t xpsr;
} port_stack_frame_t;

// To allow assembly handlers to access the current task's stack pointer
volatile void *port_current_task_sp = NULL;

void port_create_task(os_tcb_t *tcb) {
    if (tcb == NULL || tcb->stack_base == NULL || tcb->stack_size == 0) return;

    // Stack grows downwards. Align to 8 bytes as required by AAPCS
    uint32_t *stack_top = (uint32_t *)((uintptr_t)tcb->stack_base + tcb->stack_size);
    stack_top = (uint32_t *)((uintptr_t)stack_top & ~0x07);

    // Reserve space for the initial stack frame
    stack_top -= (sizeof(port_stack_frame_t) / sizeof(uint32_t));
    port_stack_frame_t *frame = (port_stack_frame_t *)stack_top;

    // Initialize all registers to 0 for debugging cleanliness
    for (int i = 0; i < sizeof(port_stack_frame_t) / sizeof(uint32_t); i++) {
        ((uint32_t *)frame)[i] = 0;
    }

    // Set Initial Program Counter (PC) to the task function
    frame->pc = (uint32_t)tcb->task;
    
    // Set parameter (r0) to the task argument
    frame->r0 = (uint32_t)tcb->arg;
    
    // Set xPSR to default value (Thumb bit MUST be set)
    frame->xpsr = 0x01000000;
    
    // Set LR to a known return value to catch tasks that return instead of exiting
    // Ideally this would point to a port_task_exit function
    frame->lr = 0xFFFFFFFD;

    // Save the new stack pointer into the TCB
    tcb->stack_ptr = (os_stack_t *)stack_top;
}

void port_trigger_context_switch(void) {
    PORT_NVIC_INT_CTRL_REG = PORT_NVIC_PENDSVSET_BIT;
    __asm volatile("dsb");
    __asm volatile("isb");
}

void port_yield(void) {
    port_trigger_context_switch();
}

void port_setup_systick(void) {
    // Configure SysTick to trigger every (CPU_CLOCK / TICK_RATE) cycles
    PORT_SYSTICK_LOAD_REG = (CONFIG_CPU_CLOCK_HZ / CONFIG_TICK_RATE_HZ) - 1;
    PORT_SYSTICK_CURRENT_VALUE_REG = 0;
    
    // Enable SysTick, Enable Interrupts, Use Processor Clock
    PORT_SYSTICK_CTRL_REG = 0x07;
}

void port_start_scheduler(void) {
    os_tcb_t *next = os_scheduler_get_next();
    if (next != NULL) {
        os_scheduler_remove(next);
        os_scheduler_set_current(next);
        next->state = OS_TASK_RUNNING;
        
        // Update global SP tracker for assembly handler
        port_current_task_sp = next->stack_ptr;
        
        port_setup_systick();
        port_start_first_task(); // Will not return
    }
}

// SysTick Handler (C portion)
void SysTick_Handler(void) {
    // In a real port, we might want to disable interrupts here briefly
    os_tick_handler();
    
    // Trigger a context switch if a higher priority task woke up
    // os_tick_handler already calls os_task_unblock which might wake a higher priority task.
    // In our OS, port_yield is usually called inside os_task_unblock if priority > current.
    // Wait, os_task_unblock currently calls os_task_yield directly if priority > current?
    // Actually, os_task_unblock doesn't call yield, the caller (e.g. os_tick_handler caller) does.
    // So we just unconditionally trigger a context switch (or check if current != highest ready).
    
    os_tcb_t *current = os_scheduler_current();
    os_tcb_t *next = os_scheduler_get_next();
    
    if (next != NULL && next != current) {
        port_trigger_context_switch();
    }
}

// PendSV Handler (C portion - actually done in asm, but here is the logic it implements)
// The assembly PendSV_Handler will:
// 1. Push r4-r11 onto current PSP
// 2. Save PSP into current TCB's stack_ptr
// 3. Call port_context_switch() to update scheduler state
// 4. Load PSP from new TCB's stack_ptr
// 5. Pop r4-r11 from new PSP
// 6. Return from exception (hardware restores r0-r3, r12, lr, pc, xpsr)

void port_context_switch(void) {
    os_tcb_t *prev = os_scheduler_current();
    
    // Save current stack pointer from assembly into TCB
    if (prev != NULL) {
        prev->stack_ptr = (os_stack_t *)port_current_task_sp;
        
        if (prev->state == OS_TASK_RUNNING) {
            prev->state = OS_TASK_READY;
            os_scheduler_add(prev);
        }
    }
    
    os_tcb_t *next = os_scheduler_get_next();
    if (next != NULL) {
        os_scheduler_remove(next);
        os_scheduler_set_current(next);
        next->state = OS_TASK_RUNNING;
        
        // Provide the new stack pointer back to assembly
        port_current_task_sp = next->stack_ptr;
    }
}
