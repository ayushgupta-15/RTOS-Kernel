#ifndef OS_TYPES_H
#define OS_TYPES_H

#include <stdint.h>
#include <stddef.h>

// Forward declarations
#ifdef OS_DEBUG
#include <stdlib.h>
#define OS_ASSERT(x) \
    do { \
        if (!(x)) abort(); \
    } while(0)
#else
#define OS_ASSERT(x)
#endif

typedef struct os_tcb os_tcb_t;
typedef struct os_sem os_sem_t;
typedef struct os_mutex os_mutex_t;
typedef struct os_queue os_queue_t;

// Common typedefs
typedef uint32_t os_tick_t;
typedef uint8_t os_priority_t;
typedef uint32_t os_stack_t;
typedef void (*os_task_func_t)(void *param);

// Task states
typedef enum {
    OS_TASK_READY = 0,
    OS_TASK_RUNNING,
    OS_TASK_BLOCKED,
    OS_TASK_SUSPENDED,
    OS_TASK_DELETED
} os_task_state_t;

// Error codes
typedef enum {
    OS_OK = 0,
    OS_ERR_TIMEOUT = -1,
    OS_ERR_FULL = -2,
    OS_ERR_EMPTY = -3,
    OS_ERR_NO_MEM = -4,
    OS_ERR_INVALID = -5,
    OS_ERR_BUSY = -6,
    OS_ERR_NOT_OWNER = -7
} os_err_t;

#endif // OS_TYPES_H
