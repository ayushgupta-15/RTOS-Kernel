#include "os_scheduler.h"
#include "os_task.h"
#include "os_tick.h"
#include "os_queue.h"
#include "uart.h"
#include "port_cortex_m4.h"

static os_tcb_t prod_tcb;
static os_tcb_t cons_tcb;
static os_stack_t prod_stack[256];
static os_stack_t cons_stack[256];

static os_queue_t queue;
static uint32_t queue_buffer[10];

void producer_task(void *arg) {
    (void)arg;
    uint32_t count = 0;
    while (1) {
        uart_puts("Producer: Sending message...\r\n");
        os_queue_send(&queue, &count);
        count++;
        os_task_delay(&prod_tcb, 500); // Wait 500 ticks before sending next
        os_task_yield();
    }
}

void consumer_task(void *arg) {
    (void)arg;
    uint32_t rx_msg;
    while (1) {
        uart_puts("Consumer: Waiting for message...\r\n");
        if (os_queue_receive(&queue, &rx_msg) == OS_OK) {
            uart_puts("Consumer: Received message!\r\n");
        }
    }
}

int main(void) {
    uart_puts("Booting RTOS Demo 1: Queue\r\n");
    
    os_scheduler_init();
    os_tick_init();
    os_queue_init(&queue, queue_buffer, 10, sizeof(uint32_t));
    
    os_task_create(&cons_tcb, "Consumer", consumer_task, NULL, 5, cons_stack, sizeof(cons_stack));
    os_task_create(&prod_tcb, "Producer", producer_task, NULL, 4, prod_stack, sizeof(prod_stack));
    
    port_start_scheduler();
    while(1);
    return 0;
}
