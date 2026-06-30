#ifndef OS_TICK_H
#define OS_TICK_H

#include "os_types.h"
#include "os_tcb.h"

void os_tick_init(void);
void os_tick_handler(void);
void os_task_delay(os_tcb_t *task, os_tick_t ticks);
os_tick_t os_tick_get(void);
uint32_t os_delay_list_size(void);

#endif // OS_TICK_H
