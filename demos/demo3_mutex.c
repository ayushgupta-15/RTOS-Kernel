#include "os_scheduler.h"
#include "os_task.h"
#include "os_tick.h"
#include "os_mutex.h"
#include "uart.h"
#include "port_cortex_m4.h"

static os_tcb_t t_low, t_med, t_high;
static os_stack_t s_low[256], s_med[256], s_high[256];

static os_mutex_t shared_mutex;

void low_task(void *arg) {
    (void)arg;
    while (1) {
        uart_puts("LOW: Attempting to lock mutex...\r\n");
        os_mutex_lock(&shared_mutex);
        uart_puts("LOW: Mutex locked. Simulating work...\r\n");
        
        // Simulate long work by delaying (so HIGH and MED can wake up)
        // Wait, if we delay, we block, which lets HIGH run? No, HIGH is already delayed.
        // We will just do a busy wait so we hold the CPU while holding the mutex.
        // But we need HIGH and MED to wake up during this time.
        // If we busy wait, SysTick still fires, and when HIGH's delay expires, HIGH preempts!
        
        volatile uint32_t i = 0;
        for (i = 0; i < 20000000; i++); // Busy wait
        
        uart_puts("LOW: Releasing mutex...\r\n");
        os_mutex_unlock(&shared_mutex);
        
        os_task_delay(&t_low, 1000);
        os_task_yield();
    }
}

void med_task(void *arg) {
    (void)arg;
    // Delay initially so LOW can start
    os_task_delay(&t_med, 100);
    os_task_yield();
    
    while (1) {
        uart_puts("MED: Woke up. Executing (Preempting LOW if no inheritance)...\r\n");
        
        volatile uint32_t i = 0;
        for (i = 0; i < 10000000; i++); // Busy wait
        
        uart_puts("MED: Finished work.\r\n");
        os_task_delay(&t_med, 1000);
        os_task_yield();
    }
}

void high_task(void *arg) {
    (void)arg;
    // Delay slightly more than MED so LOW has the mutex when HIGH wakes up
    os_task_delay(&t_high, 200);
    os_task_yield();
    
    while (1) {
        uart_puts("HIGH: Woke up. Attempting to lock mutex...\r\n");
        os_mutex_lock(&shared_mutex);
        uart_puts("HIGH: Mutex locked! Priority inversion resolved.\r\n");
        
        uart_puts("HIGH: Releasing mutex...\r\n");
        os_mutex_unlock(&shared_mutex);
        
        os_task_delay(&t_high, 1000);
        os_task_yield();
    }
}

int main(void) {
    uart_puts("Booting RTOS Demo 3: Priority Inheritance\r\n");
    
    os_scheduler_init();
    os_tick_init();
    os_mutex_init(&shared_mutex);
    
    // Priority: HIGH=5, MED=4, LOW=3
    os_task_create(&t_high, "HIGH", high_task, NULL, 5, s_high, sizeof(s_high));
    os_task_create(&t_med, "MED", med_task, NULL, 4, s_med, sizeof(s_med));
    os_task_create(&t_low, "LOW", low_task, NULL, 3, s_low, sizeof(s_low));
    
    port_start_scheduler();
    while(1);
    return 0;
}
