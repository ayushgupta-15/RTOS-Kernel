#include "os_queue.h"
#include "os_scheduler.h"
#include "os_task.h"
#include <string.h>
#include <stddef.h>

#ifndef CONTAINER_OF_DELAY
#define CONTAINER_OF_DELAY(ptr, type, member) \
    ((type *)((char *)(ptr) - offsetof(type, member)))
#endif

void os_queue_init(os_queue_t *queue, void *buffer, uint32_t item_size, uint32_t max_items) {
    if (queue == NULL || buffer == NULL || item_size == 0 || max_items == 0) return;
    
    queue->buffer = buffer;
    queue->item_size = item_size;
    queue->max_items = max_items;
    queue->head = 0;
    queue->tail = 0;
    queue->count = 0;
    
    os_list_init(&queue->wait_send_list);
    os_list_init(&queue->wait_recv_list);
}

os_err_t os_queue_send(os_queue_t *queue, const void *item) {
    if (queue == NULL || item == NULL) return OS_ERR_INVALID;
    
    os_tcb_t *current = os_scheduler_current();
    
    while (queue->count == queue->max_items) {
        // Queue is full, block the sender
        os_task_block(current, OS_TASK_BLOCKED, queue);
        os_list_push_back(&queue->wait_send_list, &current->delay_node);
        os_task_yield();
    }
    
    // Copy item into the ring buffer
    char *dest = (char *)queue->buffer + (queue->tail * queue->item_size);
    memcpy(dest, item, queue->item_size);
    
    queue->tail = (queue->tail + 1) % queue->max_items;
    queue->count++;
    
    // Wake up a waiting receiver if any
    if (!os_list_is_empty(&queue->wait_recv_list)) {
        os_list_node_t *node = os_list_pop_front(&queue->wait_recv_list);
        os_tcb_t *task = CONTAINER_OF_DELAY(node, os_tcb_t, delay_node);
        os_task_unblock(task);
        
        if (task->priority > current->priority) {
            os_task_yield();
        }
    }
    
    return OS_OK;
}

os_err_t os_queue_receive(os_queue_t *queue, void *item) {
    if (queue == NULL || item == NULL) return OS_ERR_INVALID;
    
    os_tcb_t *current = os_scheduler_current();
    
    while (queue->count == 0) {
        // Queue is empty, block the receiver
        os_task_block(current, OS_TASK_BLOCKED, queue);
        os_list_push_back(&queue->wait_recv_list, &current->delay_node);
        os_task_yield();
    }
    
    // Copy item out of the ring buffer
    char *src = (char *)queue->buffer + (queue->head * queue->item_size);
    memcpy(item, src, queue->item_size);
    
    queue->head = (queue->head + 1) % queue->max_items;
    queue->count--;
    
    // Wake up a waiting sender if any
    if (!os_list_is_empty(&queue->wait_send_list)) {
        os_list_node_t *node = os_list_pop_front(&queue->wait_send_list);
        os_tcb_t *task = CONTAINER_OF_DELAY(node, os_tcb_t, delay_node);
        os_task_unblock(task);
        
        if (task->priority > current->priority) {
            os_task_yield();
        }
    }
    
    return OS_OK;
}
