#ifndef OS_TCB_H
#define OS_TCB_H

#include "os_types.h"
#include "os_list.h"

struct os_tcb {
    const char *name;
    os_task_func_t task;
    void *arg;
    os_priority_t priority;
    os_priority_t original_priority;
    os_task_state_t state;
    os_stack_t *stack_base;
    uint32_t stack_size;
    os_stack_t *stack_ptr;
    os_list_node_t ready_node;
    os_list_node_t delay_node;
    os_tick_t wake_tick;
    void *wait_object;
};

#endif // OS_TCB_H
