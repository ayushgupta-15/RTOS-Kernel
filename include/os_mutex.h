#ifndef OS_MUTEX_H
#define OS_MUTEX_H

#include "os_types.h"
#include "os_list.h"
#include "os_tcb.h"

struct os_mutex {
    os_tcb_t *owner;
    uint32_t lock_count;
    os_list_t wait_list;
};

void os_mutex_init(os_mutex_t *mutex);
os_err_t os_mutex_lock(os_mutex_t *mutex);
os_err_t os_mutex_unlock(os_mutex_t *mutex);

#endif // OS_MUTEX_H
