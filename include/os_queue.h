#ifndef OS_QUEUE_H
#define OS_QUEUE_H

#include "os_types.h"
#include "os_list.h"

struct os_queue {
    void *buffer;
    uint32_t item_size;
    uint32_t max_items;
    
    uint32_t head;
    uint32_t tail;
    uint32_t count;
    
    os_list_t wait_send_list;
    os_list_t wait_recv_list;
};

void os_queue_init(os_queue_t *queue, void *buffer, uint32_t item_size, uint32_t max_items);
os_err_t os_queue_send(os_queue_t *queue, const void *item);
os_err_t os_queue_receive(os_queue_t *queue, void *item);

#endif // OS_QUEUE_H
