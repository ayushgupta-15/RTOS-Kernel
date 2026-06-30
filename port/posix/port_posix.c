#define _XOPEN_SOURCE 600
#include "port_posix.h"
#include "os_scheduler.h"
#include <ucontext.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>

static ucontext_t main_ctx; // Context to return to when scheduler stops (if ever)

void port_init(void) {
    // Nothing needed for basic POSIX init yet
}

static void port_task_wrapper(void) {
    os_tcb_t *task = os_scheduler_current();
    if (task != NULL && task->task != NULL) {
        task->task(task->arg);
    }
    
    // Task returned (it shouldn't in a real RTOS)
    // We should transition to DELETED state, but for now we'll just yield forever
    if (task != NULL) {
        task->state = OS_TASK_DELETED;
    }
    while (1) {
        port_yield();
    }
}

void port_create_task(os_tcb_t *tcb) {
    // Allocate ucontext_t at the top of the task's stack, properly aligned
    uintptr_t stack_top = (uintptr_t)tcb->stack_base + tcb->stack_size;
    stack_top &= ~(uintptr_t)0xF; // 16-byte alignment
    
    ucontext_t *ctx = (ucontext_t *)(stack_top - sizeof(ucontext_t));
    
    getcontext(ctx);
    ctx->uc_stack.ss_sp = tcb->stack_base;
    ctx->uc_stack.ss_size = (uintptr_t)ctx - (uintptr_t)tcb->stack_base;
    ctx->uc_link = NULL;
    
    makecontext(ctx, port_task_wrapper, 0);
    
    // Save context pointer in TCB
    tcb->stack_ptr = (os_stack_t *)ctx;
}

void port_start_scheduler(void) {
    os_tcb_t *next = os_scheduler_get_next();
    if (next != NULL) {
        os_scheduler_remove(next);
        os_scheduler_set_current(next);
        next->state = OS_TASK_RUNNING;
        
        ucontext_t *next_ctx = (ucontext_t *)next->stack_ptr;
        swapcontext(&main_ctx, next_ctx);
    }
}

void port_yield(void) {
    os_tcb_t *prev = os_scheduler_current();
    
    // If the task was RUNNING and yielded cooperatively, it goes back to READY
    if (prev != NULL && prev->state == OS_TASK_RUNNING) {
        prev->state = OS_TASK_READY;
        os_scheduler_add(prev);
    }
    
    os_tcb_t *next = os_scheduler_get_next();
    if (next == NULL) {
        return; // Should never happen if idle task exists
    }
    
    os_scheduler_remove(next);
    os_scheduler_set_current(next);
    next->state = OS_TASK_RUNNING;
    
#ifdef OS_DEBUG
    os_scheduler_validate();
#endif

    if (prev != next) {
        ucontext_t *prev_ctx = (ucontext_t *)prev->stack_ptr;
        ucontext_t *next_ctx = (ucontext_t *)next->stack_ptr;
        swapcontext(prev_ctx, next_ctx);
    }
}
