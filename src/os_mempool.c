#include "os_mempool.h"
#include "os_scheduler.h"
#include "os_task.h"
#include <stddef.h>
#include <string.h>

#ifndef CONTAINER_OF_DELAY
#define CONTAINER_OF_DELAY(ptr, type, member) \
    ((type *)((char *)(ptr) - offsetof(type, member)))
#endif

// To ensure we can store a pointer inside a free block, block_size must be >= sizeof(void*)
#define ALIGN_UP(val, align) (((val) + (align) - 1) & ~((align) - 1))

void os_mempool_init(os_mempool_t *pool, void *buffer, uint32_t block_size, uint32_t block_count) {
    if (pool == NULL || buffer == NULL || block_count == 0) return;
    
    // Ensure block size is at least big enough to hold a pointer
    if (block_size < sizeof(void *)) {
        block_size = sizeof(void *);
    }
    
    // Ensure block size is aligned to pointer size
    block_size = ALIGN_UP(block_size, sizeof(void *));
    
    pool->buffer = buffer;
    pool->block_size = block_size;
    pool->block_count = block_count;
    pool->free_count = block_count;
    
    os_list_init(&pool->wait_list);
    
    // Initialize the free list (intrusive singly linked list)
    char *curr = (char *)buffer;
    pool->free_list = curr;
    
    for (uint32_t i = 0; i < block_count - 1; i++) {
        void **next_ptr = (void **)curr;
        *next_ptr = curr + block_size;
        curr += block_size;
    }
    
    // Last block points to NULL
    void **last_ptr = (void **)curr;
    *last_ptr = NULL;
}

os_err_t os_mempool_alloc(os_mempool_t *pool, void **block) {
    if (pool == NULL || block == NULL) return OS_ERR_INVALID;
    
    os_tcb_t *current = os_scheduler_current();
    
    while (pool->free_count == 0) {
        // Pool is empty, block the task
        os_task_block(current, OS_TASK_BLOCKED, pool);
        
        // Priority ordered insertion
        os_list_node_t *curr_node = pool->wait_list.head;
        while (curr_node != NULL) {
            os_tcb_t *task = CONTAINER_OF_DELAY(curr_node, os_tcb_t, delay_node);
            if (current->priority > task->priority) {
                break;
            }
            curr_node = curr_node->next;
        }
        
        if (curr_node == NULL) {
            os_list_push_back(&pool->wait_list, &current->delay_node);
        } else {
            os_list_node_t *prev_node = curr_node->prev;
            current->delay_node.next = curr_node;
            current->delay_node.prev = prev_node;
            curr_node->prev = &current->delay_node;
            if (prev_node != NULL) {
                prev_node->next = &current->delay_node;
            } else {
                pool->wait_list.head = &current->delay_node;
            }
            pool->wait_list.size++;
        }
        
        os_task_yield();
    }
    
    // Pop block from free list
    void *allocated = pool->free_list;
    void **next_ptr = (void **)allocated;
    pool->free_list = *next_ptr;
    pool->free_count--;
    
    *block = allocated;
    
#ifdef OS_DEBUG
    memset(allocated, 0xCD, pool->block_size);
#endif
    
    return OS_OK;
}

os_err_t os_mempool_free(os_mempool_t *pool, void *block) {
    if (pool == NULL || block == NULL) return OS_ERR_INVALID;
    
    // Verify block is within pool bounds (basic safety check)
    char *ptr = (char *)block;
    char *start = (char *)pool->buffer;
    char *end = start + (pool->block_size * pool->block_count);
    
    if (ptr < start || ptr >= end || ((ptr - start) % pool->block_size) != 0) {
        return OS_ERR_INVALID; // Block is invalid or not aligned properly
    }
    
#ifdef OS_DEBUG
    memset(block, 0xEF, pool->block_size);
#endif
    
    // Push block back onto free list
    void **next_ptr = (void **)block;
    *next_ptr = pool->free_list;
    pool->free_list = block;
    pool->free_count++;
    
    // Wake up highest priority waiting task
    if (!os_list_is_empty(&pool->wait_list)) {
        os_list_node_t *node = os_list_pop_front(&pool->wait_list);
        os_tcb_t *task = CONTAINER_OF_DELAY(node, os_tcb_t, delay_node);
        
        os_task_unblock(task);
        
        os_tcb_t *current = os_scheduler_current();
        if (current != NULL && task->priority > current->priority) {
            os_task_yield();
        }
    }
    
    return OS_OK;
}
