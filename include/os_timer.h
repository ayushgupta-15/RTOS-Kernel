#ifndef OS_TIMER_H
#define OS_TIMER_H

#include "os_types.h"
#include "os_list.h"

typedef struct os_timer os_timer_t;

typedef void (*os_timer_callback_t)(os_timer_t *timer, void *arg);

struct os_timer {
    const char *name;
    os_tick_t period;
    os_tick_t expire_tick;
    bool is_periodic;
    bool is_active;
    
    os_timer_callback_t callback;
    void *arg;
    
    os_list_node_t timer_node;
};

void os_timer_init(void);

os_err_t os_timer_create(os_timer_t *timer, const char *name, os_tick_t period, bool is_periodic, os_timer_callback_t callback, void *arg);
os_err_t os_timer_start(os_timer_t *timer);
os_err_t os_timer_stop(os_timer_t *timer);

// Must be called from the system tick handler
void os_timer_tick(void);

#endif // OS_TIMER_H
