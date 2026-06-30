#ifndef OS_MEMPOOL_H
#define OS_MEMPOOL_H

#include "os_types.h"
#include "os_list.h"

typedef struct {
    void *buffer;
    uint32_t block_size;
    uint32_t block_count;
    
    void *free_list; // Pointer to the first free block
    uint32_t free_count;
    
    os_list_t wait_list;
} os_mempool_t;

void os_mempool_init(os_mempool_t *pool, void *buffer, uint32_t block_size, uint32_t block_count);
os_err_t os_mempool_alloc(os_mempool_t *pool, void **block);
os_err_t os_mempool_free(os_mempool_t *pool, void *block);

#endif // OS_MEMPOOL_H
