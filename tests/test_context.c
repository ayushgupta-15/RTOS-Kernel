#include <stdio.h>
#include <stdlib.h>
#include "port_posix.h"
#include "os_scheduler.h"
#include "os_task.h"

static os_tcb_t tcb_a, tcb_b, tcb_c;
static os_stack_t stack_a[2048];
static os_stack_t stack_b[2048];
static os_stack_t stack_c[2048];

static int print_count = 0;
static int counter_a = 0;
static int counter_b = 0;
static int counter_c = 0;

static void check_and_exit() {
    if (counter_a == 1000 && counter_b == 1000 && counter_c == 1000) {
        printf("\n\n%d\n\n%d\n\n%d\n\n", counter_a, counter_b, counter_c);
        printf("--------------------------------\n");
        printf("ALL TESTS PASSED\n");
        printf("--------------------------------\n");
        exit(0);
    }
}

static void task_a(void *arg) {
    (void)arg;
    while (1) {
        if (print_count < 12) {
            printf("A");
            print_count++;
        }
        if (counter_a < 1000) counter_a++;
        check_and_exit();
        os_task_yield();
    }
}

static void task_b(void *arg) {
    (void)arg;
    while (1) {
        if (print_count < 12) {
            printf("B");
            print_count++;
        }
        if (counter_b < 1000) counter_b++;
        check_and_exit();
        os_task_yield();
    }
}

static void task_c(void *arg) {
    (void)arg;
    while (1) {
        if (print_count < 12) {
            printf("C");
            print_count++;
        }
        if (counter_c < 1000) counter_c++;
        check_and_exit();
        os_task_yield();
    }
}

int main(void) {
    printf("--------------------------------\n");
    printf("RTOS Context Switching Tests\n");
    printf("--------------------------------\n\n");

    port_init();
    os_scheduler_init();

    os_task_create(&tcb_a, "Task A", task_a, NULL, 5, stack_a, sizeof(stack_a));
    os_task_create(&tcb_b, "Task B", task_b, NULL, 5, stack_b, sizeof(stack_b));
    os_task_create(&tcb_c, "Task C", task_c, NULL, 5, stack_c, sizeof(stack_c));

    port_start_scheduler();

    return 0;
}
