#include <stdio.h>
#include <stdlib.h>
#include <string.h>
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
static char sequence[13];

static void record_and_print(char c) {
    if (print_count < 12) {
        sequence[print_count] = c;
        putchar(c);
        print_count++;
    }
}

static void check_and_exit() {
    if (counter_a == 1000 && counter_b == 1000 && counter_c == 1000) {
        int errors = 0;
        sequence[12] = '\0';

        printf("\n\n%d\n\n%d\n\n%d\n\n", counter_a, counter_b, counter_c);

        // Round-robin across equal priorities means A, B, C should each get
        // exactly one turn per rotation, in creation order.
        if (strcmp(sequence, "ABCABCABCABC") == 0) {
            printf("PASS: Round-Robin Sequence\n\n");
        } else {
            printf("FAIL: Round-Robin Sequence (got \"%s\")\n\n", sequence);
            errors++;
        }

        printf("--------------------------------\n");
        if (errors == 0) {
            printf("ALL TESTS PASSED\n");
        } else {
            printf("SOME TESTS FAILED: %d errors\n", errors);
        }
        printf("--------------------------------\n");
        exit(errors > 0 ? 1 : 0);
    }
}

static void task_a(void *arg) {
    (void)arg;
    while (1) {
        record_and_print('A');
        if (counter_a < 1000) counter_a++;
        check_and_exit();
        os_task_yield();
    }
}

static void task_b(void *arg) {
    (void)arg;
    while (1) {
        record_and_print('B');
        if (counter_b < 1000) counter_b++;
        check_and_exit();
        os_task_yield();
    }
}

static void task_c(void *arg) {
    (void)arg;
    while (1) {
        record_and_print('C');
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
