#include "os_task.h"
#include "os_scheduler.h"
#include "os_config.h"
#ifdef PORT_CORTEX_M4
#include "port_cortex_m4.h"
#else
#include "port_posix.h"
#endif

os_err_t os_task_create(
    os_tcb_t *tcb,
    const char *name,
    os_task_func_t task,
    void *arg,
    os_priority_t priority,
    os_stack_t *stack,
    uint32_t stack_size)
{
    if (tcb == NULL || task == NULL || stack == NULL || stack_size == 0 || priority >= MAX_PRIORITIES) {
        return OS_ERR_INVALID;
    }

    tcb->name = name;
    tcb->task = task;
    tcb->arg = arg;
    tcb->priority = priority;
    tcb->original_priority = priority;
    tcb->stack_base = stack;
    tcb->stack_size = stack_size;
    
    tcb->state = OS_TASK_READY;
    tcb->wait_object = NULL;
    
    tcb->ready_node.next = NULL;
    tcb->ready_node.prev = NULL;
    tcb->delay_node.next = NULL;
    tcb->delay_node.prev = NULL;

    port_create_task(tcb);
    os_scheduler_add(tcb);

    return OS_OK;
}

void os_task_yield(void) {
    port_yield();
}

void os_task_block(os_tcb_t *task, os_task_state_t reason, void *wait_object) {
    if (task == NULL) return;
    
    os_scheduler_remove(task);
    
    task->state = reason;
    task->wait_object = wait_object;
}

void os_task_unblock(os_tcb_t *task) {
    if (task == NULL) return;
    task->state = OS_TASK_READY;
    task->wait_object = NULL;
    os_scheduler_add(task);
}
