#include "os_tick.h"
#include "os_scheduler.h"
#include "os_list.h"
#include <stddef.h>

static os_tick_t system_tick;
static os_list_t delayed_list;

// Helper to get tcb from its delay_node field
#define CONTAINER_OF_DELAY(ptr, type, member) \
    ((type *)((char *)(ptr) - offsetof(type, member)))

void os_tick_init(void) {
    system_tick = 0;
    os_list_init(&delayed_list);
}

void os_tick_handler(void) {
    system_tick++;

    os_list_node_t *curr = delayed_list.head;
    while (curr != NULL) {
        os_list_node_t *next = curr->next;
        os_tcb_t *task = CONTAINER_OF_DELAY(curr, os_tcb_t, delay_node);
        
        if (system_tick >= task->wake_tick) {
            // Task has expired, remove from delay list
            os_list_remove(&delayed_list, curr);
            
            // Add back to ready queue
            task->state = OS_TASK_READY;
            os_scheduler_add(task);
        }
        curr = next;
    }
}

void os_task_delay(os_tcb_t *task, os_tick_t ticks) {
    if (task == NULL) return;

    if (ticks == 0) {
        // Do not block, just ensure it's ready (if not already)
        if (task->state != OS_TASK_READY) {
            task->state = OS_TASK_READY;
            os_scheduler_add(task);
        }
        return;
    }

    // Calculate wake tick
    task->wake_tick = system_tick + ticks;
    
    // Remove from scheduler if it was ready
    if (task->state == OS_TASK_READY) {
        os_scheduler_remove(task);
    }
    
    // Update state and add to delayed list
    task->state = OS_TASK_BLOCKED;
    os_list_push_back(&delayed_list, &task->delay_node);
}

os_tick_t os_tick_get(void) {
    return system_tick;
}

uint32_t os_delay_list_size(void) {
    return os_list_size(&delayed_list);
}
