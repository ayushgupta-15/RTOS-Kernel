#include "os_scheduler.h"
#include "os_task.h"
#include "os_tick.h"
#include "uart.h"
#include "port_cortex_m4.h"

static os_tcb_t t100_tcb, t500_tcb, t1000_tcb;
static os_stack_t t100_stack[256], t500_stack[256], t1000_stack[256];

void task_100ms(void *arg) {
    (void)arg;
    while (1) {
        uart_puts("[100ms] Task Executing\r\n");
        os_task_delay(&t100_tcb, 100);
        os_task_yield();
    }
}

void task_500ms(void *arg) {
    (void)arg;
    while (1) {
        uart_puts("[500ms] Task Executing\r\n");
        os_task_delay(&t500_tcb, 500);
        os_task_yield();
    }
}

void task_1000ms(void *arg) {
    (void)arg;
    while (1) {
        uart_puts("[1000ms] Task Executing\r\n");
        os_task_delay(&t1000_tcb, 1000);
        os_task_yield();
    }
}

int main(void) {
    uart_puts("Booting RTOS Demo 2: Periodic Tasks\r\n");
    
    os_scheduler_init();
    os_tick_init();
    
    os_task_create(&t100_tcb, "T100", task_100ms, NULL, 5, t100_stack, sizeof(t100_stack));
    os_task_create(&t500_tcb, "T500", task_500ms, NULL, 4, t500_stack, sizeof(t500_stack));
    os_task_create(&t1000_tcb, "T1000", task_1000ms, NULL, 3, t1000_stack, sizeof(t1000_stack));
    
    port_start_scheduler();
    while(1);
    return 0;
}
