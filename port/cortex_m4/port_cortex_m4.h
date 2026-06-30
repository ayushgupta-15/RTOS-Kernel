#ifndef PORT_CORTEX_M4_H
#define PORT_CORTEX_M4_H

#include "os_types.h"

// Hardware specific registers and macros can be added here
#define PORT_NVIC_INT_CTRL_REG      (*((volatile uint32_t *)0xE000ED04))
#define PORT_NVIC_PENDSVSET_BIT     (1UL << 28UL)
#define PORT_SYSTICK_CTRL_REG       (*((volatile uint32_t *)0xE000E010))
#define PORT_SYSTICK_LOAD_REG       (*((volatile uint32_t *)0xE000E014))
#define PORT_SYSTICK_CURRENT_VALUE_REG  (*((volatile uint32_t *)0xE000E018))

// Forward declaration of TCB
struct os_tcb;

// Initialize the task stack for Cortex-M4
void port_create_task(struct os_tcb *tcb);

// Yield the current task (triggers PendSV)
void port_yield(void);

// Triggers a context switch explicitly
void port_trigger_context_switch(void);

// Start the scheduler (starts the first task and enables SysTick)
void port_start_scheduler(void);

#endif // PORT_CORTEX_M4_H
