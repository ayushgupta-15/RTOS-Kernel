#include <stdio.h>
#include <stdlib.h>
#include "os_scheduler.h"
#include "os_task.h"
#include "os_config.h"

// Dummy task
void dummy_task(void *arg) { (void)arg; }

int main(void) {
    int errors = 0;

    printf("--------------------------------\n");
    printf("RTOS Scheduler Tests\n");
    printf("--------------------------------\n\n");

    // Test 1: Init
    os_scheduler_init();
    if (os_scheduler_ready_count() == 1 && os_scheduler_get_next() != NULL) {
        printf("PASS: Init\n\n");
    } else {
        printf("FAIL: Init\n\n");
        errors++;
    }

    // Test 2: Single Task
    os_scheduler_init();
    os_tcb_t tcbA;
    os_stack_t stackA[2048];
    os_task_create(&tcbA, "TaskA", dummy_task, NULL, 5, stackA, sizeof(stackA));
    
    if (os_scheduler_ready_count() == 2 && os_scheduler_get_next() == &tcbA) {
        printf("PASS: Single Task\n\n");
    } else {
        printf("FAIL: Single Task\n\n");
        errors++;
    }

    // Test 3: Priority Selection
    os_scheduler_init();
    os_tcb_t tcb2, tcb5, tcb9, tcb1;
    os_stack_t s2[2048], s5[2048], s9[2048], s1[2048];
    os_task_create(&tcb2, "P2", dummy_task, NULL, 2, s2, sizeof(s2));
    os_task_create(&tcb5, "P5", dummy_task, NULL, 5, s5, sizeof(s5));
    os_task_create(&tcb9, "P9", dummy_task, NULL, 9, s9, sizeof(s9));
    os_task_create(&tcb1, "P1", dummy_task, NULL, 1, s1, sizeof(s1));

    if (os_scheduler_ready_count() == 5 && os_scheduler_get_next() == &tcb9) {
        printf("PASS: Priority Selection\n\n");
    } else {
        printf("FAIL: Priority Selection\n\n");
        errors++;
    }

    // Test 4: Remove Highest
    os_scheduler_remove(&tcb9);
    if (os_scheduler_ready_count() == 4 && os_scheduler_get_next() == &tcb5) {
        printf("PASS: Remove Highest\n\n");
    } else {
        printf("FAIL: Remove Highest\n\n");
        errors++;
    }

    // Test 5: Equal Priority
    os_scheduler_init();
    os_tcb_t tcbA7, tcbB7, tcbC7;
    os_stack_t sA7[2048], sB7[2048], sC7[2048];
    os_task_create(&tcbA7, "TaskA", dummy_task, NULL, 7, sA7, sizeof(sA7));
    os_task_create(&tcbB7, "TaskB", dummy_task, NULL, 7, sB7, sizeof(sB7));
    os_task_create(&tcbC7, "TaskC", dummy_task, NULL, 7, sC7, sizeof(sC7));
    
    // First in should be first out (FIFO) for equal priorities without rotation
    if (os_scheduler_ready_count() == 4 && os_scheduler_get_next() == &tcbA7) {
        printf("PASS: Equal Priority\n\n");
    } else {
        printf("FAIL: Equal Priority\n\n");
        errors++;
    }

    // Test 6: Random Regression (500)
    os_scheduler_init();
    os_tcb_t tcbs[500];
    os_stack_t stacks[500][2048];
    int ref_highest = -1;
    int rand_errs = 0;

    for (int i = 0; i < 500; i++) {
        int prio = rand() % MAX_PRIORITIES;
        os_task_create(&tcbs[i], "R", dummy_task, NULL, prio, stacks[i], sizeof(stacks[i]));
        
        if (prio > ref_highest) {
            ref_highest = prio;
        }
        
        os_tcb_t *sched_next = os_scheduler_get_next();
        if (sched_next->priority != (os_priority_t)ref_highest) {
            rand_errs++;
        }
    }

    if (rand_errs == 0) {
        printf("PASS: Random Regression (500)\n");
    } else {
        printf("FAIL: Random Regression (500)\n");
        errors++;
    }

    printf("\n--------------------------------\n");
    if (errors == 0) {
        printf("ALL TESTS PASSED\n");
    } else {
        printf("SOME TESTS FAILED: %d errors\n", errors);
    }
    printf("--------------------------------\n");

    return errors;
}
