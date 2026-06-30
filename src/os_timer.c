#include "os_timer.h"
#include "os_tick.h"
#include <stddef.h>

static os_list_t active_timers;

#ifndef CONTAINER_OF
#define CONTAINER_OF(ptr, type, member) \
    ((type *)((char *)(ptr) - offsetof(type, member)))
#endif

void os_timer_init(void) {
    os_list_init(&active_timers);
}

os_err_t os_timer_create(os_timer_t *timer, const char *name, os_tick_t period, bool is_periodic, os_timer_callback_t callback, void *arg) {
    if (timer == NULL || callback == NULL || period == 0) return OS_ERR_INVALID;
    
    timer->name = name;
    timer->period = period;
    timer->is_periodic = is_periodic;
    timer->callback = callback;
    timer->arg = arg;
    timer->is_active = false;
    
    timer->timer_node.next = NULL;
    timer->timer_node.prev = NULL;
    
    return OS_OK;
}

os_err_t os_timer_start(os_timer_t *timer) {
    if (timer == NULL) return OS_ERR_INVALID;
    
    // If it's already active, we must remove it first to restart it
    if (timer->is_active) {
        os_list_remove(&active_timers, &timer->timer_node);
    }
    
    timer->expire_tick = os_tick_get() + timer->period;
    timer->is_active = true;
    
    // Insert into sorted active_timers list (ordered by expire_tick)
    os_list_node_t *curr = active_timers.head;
    while (curr != NULL) {
        os_timer_t *t = CONTAINER_OF(curr, os_timer_t, timer_node);
        // Simple tick comparison, not handling tick overflow for this educational kernel
        if (timer->expire_tick < t->expire_tick) {
            break;
        }
        curr = curr->next;
    }
    
    if (curr == NULL) {
        os_list_push_back(&active_timers, &timer->timer_node);
    } else {
        os_list_node_t *prev_node = curr->prev;
        timer->timer_node.next = curr;
        timer->timer_node.prev = prev_node;
        curr->prev = &timer->timer_node;
        if (prev_node != NULL) {
            prev_node->next = &timer->timer_node;
        } else {
            active_timers.head = &timer->timer_node;
        }
        active_timers.size++;
    }
    
    return OS_OK;
}

os_err_t os_timer_stop(os_timer_t *timer) {
    if (timer == NULL) return OS_ERR_INVALID;
    
    if (timer->is_active) {
        os_list_remove(&active_timers, &timer->timer_node);
        timer->is_active = false;
    }
    
    return OS_OK;
}

void os_timer_tick(void) {
    os_tick_t current = os_tick_get();
    
    while (!os_list_is_empty(&active_timers)) {
        os_list_node_t *head_node = active_timers.head;
        os_timer_t *timer = CONTAINER_OF(head_node, os_timer_t, timer_node);
        
        if (current >= timer->expire_tick) {
            // Timer expired!
            os_list_remove(&active_timers, &timer->timer_node);
            timer->is_active = false;
            
            // Execute callback in the context of the tick handler
            // Note: In a production RTOS, this would often be deferred to a Timer Task
            if (timer->callback) {
                timer->callback(timer, timer->arg);
            }
            
            // If periodic, restart it
            if (timer->is_periodic) {
                os_timer_start(timer);
            }
        } else {
            // Since list is sorted, we can stop checking
            break;
        }
    }
}
