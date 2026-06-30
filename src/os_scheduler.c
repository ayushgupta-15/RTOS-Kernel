#include "os_scheduler.h"
#include "os_list.h"
#include "os_config.h"
#include <stddef.h>

static os_list_t ready_queues[MAX_PRIORITIES];
static uint32_t ready_bitmap;
static uint32_t total_ready_count;
static os_tcb_t *current_task;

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
