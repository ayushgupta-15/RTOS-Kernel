#ifndef OS_TASK_H
#define OS_TASK_H

#include "os_types.h"
#include "os_tcb.h"

os_err_t os_task_create(
    os_tcb_t *tcb,
    const char *name,
    os_task_func_t task,
    void *arg,
    os_priority_t priority,
    os_stack_t *stack,
    uint32_t stack_size);

void os_task_yield(void);
void os_task_block(os_tcb_t *task, os_task_state_t reason, void *wait_object);
void os_task_unblock(os_tcb_t *task);

#endif // OS_TASK_H
