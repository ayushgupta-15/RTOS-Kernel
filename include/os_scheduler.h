#ifndef OS_SCHEDULER_H
#define OS_SCHEDULER_H

#include "os_types.h"
#include "os_tcb.h"

void os_scheduler_init(void);
void os_scheduler_add(os_tcb_t *tcb);
void os_scheduler_remove(os_tcb_t *tcb);
os_tcb_t *os_scheduler_get_next(void);
os_tcb_t *os_scheduler_current(void);
void os_scheduler_set_current(os_tcb_t *tcb);
uint32_t os_scheduler_ready_count(void);
bool os_scheduler_has_ready_tasks(void);

#ifdef OS_DEBUG
void os_scheduler_validate(void);
#endif

#endif // OS_SCHEDULER_H
