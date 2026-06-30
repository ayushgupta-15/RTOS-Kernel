#include "os_scheduler.h"
#include "os_list.h"
#include "os_config.h"
#include <stddef.h>

static os_list_t ready_queues[MAX_PRIORITIES];
static uint32_t ready_bitmap;
static uint32_t total_ready_count;
static os_tcb_t *current_task;

static os_tcb_t idle_tcb;
static os_stack_t idle_stack[256];
extern void os_task_yield(void);

static void idle_task_func(void *arg) {
    (void)arg;
    while (1) {
        os_task_yield();
    }
}

// Helper to get tcb from its ready_node field
#define CONTAINER_OF(ptr, type, member) \
    ((type *)((char *)(ptr) - offsetof(type, member)))

void os_scheduler_init(void) {
    for (int i = 0; i < MAX_PRIORITIES; i++) {
        os_list_init(&ready_queues[i]);
    }
    ready_bitmap = 0;
    total_ready_count = 0;
    current_task = NULL;
    
    extern os_err_t os_task_create(
        os_tcb_t *tcb, const char *name, os_task_func_t task,
        void *arg, os_priority_t priority, os_stack_t *stack,
        uint32_t stack_size);
        
    os_task_create(&idle_tcb, "idle", idle_task_func, NULL, 0, idle_stack, sizeof(idle_stack));
}

void os_scheduler_add(os_tcb_t *tcb) {
    if (tcb == NULL || tcb->priority >= MAX_PRIORITIES) return;
    
    os_list_push_back(&ready_queues[tcb->priority], &tcb->ready_node);
    ready_bitmap |= (1U << tcb->priority);
    total_ready_count++;
}

void os_scheduler_remove(os_tcb_t *tcb) {
    if (tcb == NULL || tcb->priority >= MAX_PRIORITIES) return;
    
    os_list_remove(&ready_queues[tcb->priority], &tcb->ready_node);
    if (os_list_is_empty(&ready_queues[tcb->priority])) {
        ready_bitmap &= ~(1U << tcb->priority);
    }
    total_ready_count--;
}

os_tcb_t *os_scheduler_get_next(void) {
    if (ready_bitmap == 0) return NULL;
    
    uint32_t highest_prio = 31 - __builtin_clz(ready_bitmap);
    
    os_list_node_t *node = ready_queues[highest_prio].head;
    if (node == NULL) return NULL;
    
    return CONTAINER_OF(node, os_tcb_t, ready_node);
}

os_tcb_t *os_scheduler_current(void) {
    return current_task;
}

void os_scheduler_set_current(os_tcb_t *tcb) {
    current_task = tcb;
}

uint32_t os_scheduler_ready_count(void) {
    return total_ready_count;
}

bool os_scheduler_has_ready_tasks(void) {
    return ready_bitmap != 0;
}

#ifdef OS_DEBUG
void os_scheduler_validate(void) {
    os_tcb_t *seen_tasks[MAX_TASKS];
    uint32_t seen_count = 0;
    uint32_t calculated_ready_count = 0;

    for (int i = 0; i < MAX_PRIORITIES; i++) {
        bool queue_is_empty = os_list_is_empty(&ready_queues[i]);
        bool bit_is_set = (ready_bitmap & (1U << i)) != 0;

        // Verify bitmap matches queues
        if (queue_is_empty && bit_is_set) {
            while (1); // Trap: Bit set but queue empty
        }
        if (!queue_is_empty && !bit_is_set) {
            while (1); // Trap: Queue not empty but bit clear
        }

        os_list_node_t *node = ready_queues[i].head;
        while (node != NULL) {
            os_tcb_t *task = CONTAINER_OF(node, os_tcb_t, ready_node);
            
            // Verify every task in ready queue is actually READY
            if (task->state != OS_TASK_READY) {
                while (1); // Trap: Non-ready task in ready queue
            }
            
            // Verify current task is not in ready queue
            if (task == current_task) {
                while (1); // Trap: Current task in ready queue
            }

            // Verify no duplicates
            for (uint32_t j = 0; j < seen_count; j++) {
                if (seen_tasks[j] == task) {
                    while (1); // Trap: Task appears multiple times
                }
            }
            
            if (seen_count < MAX_TASKS) {
                seen_tasks[seen_count++] = task;
            }

            calculated_ready_count++;
            node = node->next;
        }
    }

    // Verify tracked count matches actual count
    if (calculated_ready_count != total_ready_count) {
        while (1); // Trap: Ready count mismatch
    }
}
#endif
