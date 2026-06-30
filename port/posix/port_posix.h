#ifndef PORT_POSIX_H
#define PORT_POSIX_H

#include "os_tcb.h"

void port_init(void);
void port_create_task(os_tcb_t *tcb);
void port_start_scheduler(void);
void port_yield(void);

#endif // PORT_POSIX_H
