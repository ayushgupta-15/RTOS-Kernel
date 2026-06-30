#include <stdio.h>
#include "os_mutex.h"
#include "os_task.h"
#include "os_scheduler.h"
#include <stddef.h>

#define CONTAINER_OF_DELAY(ptr, type, member) \
    ((type *)((char *)(ptr) - offsetof(type, member)))

void os_mutex_init(os_mutex_t *mutex) {
    if (mutex == NULL) return;
    mutex->owner = NULL;
    mutex->lock_count = 0;
    os_list_init(&mutex->wait_list);
}

os_err_t os_mutex_lock(os_mutex_t *mutex) {
    if (mutex == NULL) return OS_ERR_INVALID;

    os_tcb_t *current = os_scheduler_current();
    if (current == NULL) return OS_ERR_INVALID;

    if (mutex->owner == NULL) {
        mutex->owner = current;
        mutex->lock_count = 1;
        return OS_OK;
    }

    if (mutex->owner == current) {
        mutex->lock_count++;
        return OS_OK;
    }

    // Priority inheritance
    if (mutex->owner->priority < current->priority) {
        if (mutex->owner->state == OS_TASK_READY) {
            os_scheduler_remove(mutex->owner);
            mutex->owner->priority = current->priority;
            os_scheduler_add(mutex->owner);
        } else {
            mutex->owner->priority = current->priority;
        }
    }

    os_task_block(current, OS_TASK_BLOCKED, mutex);

    // Priority ordered insertion
    os_list_node_t *curr_node = mutex->wait_list.head;
    while (curr_node != NULL) {
        os_tcb_t *task = CONTAINER_OF_DELAY(curr_node, os_tcb_t, delay_node);
        if (current->priority > task->priority) {
            break;
        }
        curr_node = curr_node->next;
    }
    
    if (curr_node == NULL) {
        os_list_push_back(&mutex->wait_list, &current->delay_node);
    } else {
        os_list_node_t *prev_node = curr_node->prev;
        current->delay_node.next = curr_node;
        current->delay_node.prev = prev_node;
        curr_node->prev = &current->delay_node;
        if (prev_node != NULL) {
            prev_node->next = &current->delay_node;
        } else {
            mutex->wait_list.head = &current->delay_node;
        }
        mutex->wait_list.size++;
    }

    os_task_yield();

    return OS_OK;
}

os_err_t os_mutex_unlock(os_mutex_t *mutex) {
    if (mutex == NULL) return OS_ERR_INVALID;

    os_tcb_t *current = os_scheduler_current();
    if (mutex->owner != current) {
        return OS_ERR_INVALID;
    }

    mutex->lock_count--;
    if (mutex->lock_count > 0) {
        return OS_OK;
    }

    // Restore original priority if boosted
    if (current->priority != current->original_priority) {
        if (current->state == OS_TASK_READY || current->state == OS_TASK_RUNNING) {
            os_scheduler_remove(current);
            current->priority = current->original_priority;
            os_scheduler_add(current);
        } else {
            current->priority = current->original_priority;
        }
    }

    if (os_list_is_empty(&mutex->wait_list)) {
        mutex->owner = NULL;
    } else {
        os_list_node_t *node = os_list_pop_front(&mutex->wait_list);
        os_tcb_t *task = CONTAINER_OF_DELAY(node, os_tcb_t, delay_node);
        
        mutex->owner = task;
        mutex->lock_count = 1;
        os_task_unblock(task);

        if (task->priority > current->priority) {
            os_task_yield();
        }
    }

    return OS_OK;
}
