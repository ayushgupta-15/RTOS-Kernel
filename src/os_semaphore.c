#include "os_semaphore.h"
#include "os_task.h"
#include "os_scheduler.h"
#include <stddef.h>

#define CONTAINER_OF_DELAY(ptr, type, member) \
    ((type *)((char *)(ptr) - offsetof(type, member)))

void os_semaphore_init(os_semaphore_t *sem, int32_t initial) {
    if (sem == NULL) return;
    sem->count = initial;
    os_list_init(&sem->wait_list);
}

os_err_t os_semaphore_wait(os_semaphore_t *sem) {
    if (sem == NULL) return OS_ERR_INVALID;

    if (sem->count > 0) {
        sem->count--;
        return OS_OK;
    }

    os_tcb_t *current = os_scheduler_current();
    if (current == NULL) return OS_ERR_INVALID;

    os_task_block(current, OS_TASK_BLOCKED, sem);
    
    // Priority ordered insertion
    os_list_node_t *curr_node = sem->wait_list.head;
    while (curr_node != NULL) {
        os_tcb_t *task = CONTAINER_OF_DELAY(curr_node, os_tcb_t, delay_node);
        if (current->priority > task->priority) {
            break;
        }
        curr_node = curr_node->next;
    }
    
    if (curr_node == NULL) {
        os_list_push_back(&sem->wait_list, &current->delay_node);
    } else {
        os_list_node_t *prev_node = curr_node->prev;
        current->delay_node.next = curr_node;
        current->delay_node.prev = prev_node;
        curr_node->prev = &current->delay_node;
        if (prev_node != NULL) {
            prev_node->next = &current->delay_node;
        } else {
            sem->wait_list.head = &current->delay_node;
        }
        sem->wait_list.size++;
    }

    // Yield to let someone else run
    os_task_yield();

    return OS_OK;
}

os_err_t os_semaphore_post(os_semaphore_t *sem) {
    if (sem == NULL) return OS_ERR_INVALID;

    if (os_list_is_empty(&sem->wait_list)) {
        sem->count++;
    } else {
        // Wake highest priority waiter
        os_list_node_t *node = os_list_pop_front(&sem->wait_list);
        os_tcb_t *task = CONTAINER_OF_DELAY(node, os_tcb_t, delay_node);
        
        os_task_unblock(task);
        
        // If the woken task has a higher priority than the current task, yield
        os_tcb_t *current = os_scheduler_current();
        if (current != NULL && task->priority > current->priority) {
            os_task_yield();
        }
    }
    return OS_OK;
}
