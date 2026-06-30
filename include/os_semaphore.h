#ifndef OS_SEMAPHORE_H
#define OS_SEMAPHORE_H

#include "os_types.h"
#include "os_list.h"

typedef struct {
    int32_t count;
    os_list_t wait_list;
} os_semaphore_t;

void os_semaphore_init(os_semaphore_t *sem, int32_t initial);
os_err_t os_semaphore_wait(os_semaphore_t *sem);
os_err_t os_semaphore_post(os_semaphore_t *sem);

#endif // OS_SEMAPHORE_H
