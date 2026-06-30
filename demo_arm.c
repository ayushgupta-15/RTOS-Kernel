#include "os_scheduler.h"
#include "os_task.h"
#include "os_tick.h"
#include "uart.h"
#include "port_cortex_m4.h"

static os_tcb_t task1_tcb;
static os_tcb_t task2_tcb;
static os_stack_t task1_stack[256];
static os_stack_t task2_stack[256];

void task1(void *arg) {
    (void)arg;
    while (1) {
        uart_puts("Task A is running\r\n");
        // Delay for 500 ticks (0.5s if 1ms tick)
        os_task_delay(&task1_tcb, 500);
        os_task_yield();
    }
}

void task2(void *arg) {
    (void)arg;
    while (1) {
        uart_puts("Task B is running\r\n");
        // Delay for 1000 ticks (1s)
        os_task_delay(&task2_tcb, 1000);
        os_task_yield();
    }
}

int main(void) {
    uart_puts("Booting ARM Cortex-M RTOS...\r\n");
    
    os_scheduler_init();
    os_tick_init();
    
    os_task_create(&task1_tcb, "TaskA", task1, NULL, 5, task1_stack, sizeof(task1_stack));
    os_task_create(&task2_tcb, "TaskB", task2, NULL, 4, task2_stack, sizeof(task2_stack));
    
    uart_puts("Starting scheduler...\r\n");
    port_start_scheduler();
    
    while(1);
    return 0;
}
