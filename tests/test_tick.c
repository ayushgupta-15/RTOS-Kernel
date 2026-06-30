#include <stdio.h>
#include <stdlib.h>
#include "os_tick.h"
#include "os_scheduler.h"
#include "os_task.h"
#include "os_config.h"

void dummy_task(void *arg) { (void)arg; }

int main(void) {
    int errors = 0;

    printf("--------------------------------\n");
    printf("RTOS Tick Tests\n");
    printf("--------------------------------\n\n");

    // Test 1: Tick Increment
    os_scheduler_init();
    os_tick_init();
    os_tick_handler();
    os_tick_handler();
    os_tick_handler();
    if (os_tick_get() == 3) {
        printf("PASS: Tick Increment\n\n");
    } else {
        printf("FAIL: Tick Increment\n\n");
        errors++;
    }

    // Test 2: Single Delay
    os_scheduler_init();
    os_tick_init();
    os_tcb_t tcb1;
    os_stack_t s1[2048];
    os_task_create(&tcb1, "T1", dummy_task, NULL, 5, s1, sizeof(s1));
    
    os_task_delay(&tcb1, 5);
    
    int t2_errs = 0;
    if (tcb1.state != OS_TASK_BLOCKED) t2_errs++;
    if (os_scheduler_ready_count() != 1) t2_errs++;
    if (os_delay_list_size() != 1) t2_errs++;

    for (int i = 0; i < 4; i++) {
        os_tick_handler();
    }
    
    if (tcb1.state != OS_TASK_BLOCKED) t2_errs++;

    os_tick_handler(); // 5th tick
    
    if (tcb1.state != OS_TASK_READY) t2_errs++;
    if (os_scheduler_ready_count() != 2) t2_errs++;
    if (os_delay_list_size() != 0) t2_errs++;

    if (t2_errs == 0) {
        printf("PASS: Single Delay\n\n");
    } else {
        printf("FAIL: Single Delay\n\n");
        errors++;
    }

    // Test 3: Multiple Tasks
    os_scheduler_init();
    os_tick_init();
    os_tcb_t tA, tB;
    os_stack_t sA[2048], sB[2048];
    os_task_create(&tA, "TA", dummy_task, NULL, 5, sA, sizeof(sA));
    os_task_create(&tB, "TB", dummy_task, NULL, 5, sB, sizeof(sB));
    
    os_task_delay(&tA, 3);
    os_task_delay(&tB, 7);
    
    int t3_errs = 0;
    for (int i = 0; i < 3; i++) os_tick_handler();
    if (tA.state != OS_TASK_READY || tB.state != OS_TASK_BLOCKED) t3_errs++;
    
    for (int i = 0; i < 4; i++) os_tick_handler(); // 7 total
    if (tA.state != OS_TASK_READY || tB.state != OS_TASK_READY) t3_errs++;
    
    if (t3_errs == 0) {
        printf("PASS: Multiple Tasks\n\n");
    } else {
        printf("FAIL: Multiple Tasks\n\n");
        errors++;
    }

    // Test 4: Simultaneous Wake
    os_scheduler_init();
    os_tick_init();
    os_task_create(&tA, "TA", dummy_task, NULL, 5, sA, sizeof(sA));
    os_task_create(&tB, "TB", dummy_task, NULL, 5, sB, sizeof(sB));
    
    os_task_delay(&tA, 5);
    os_task_delay(&tB, 5);
    
    int t4_errs = 0;
    for (int i = 0; i < 4; i++) os_tick_handler();
    if (tA.state != OS_TASK_BLOCKED || tB.state != OS_TASK_BLOCKED) t4_errs++;
    
    os_tick_handler();
    if (tA.state != OS_TASK_READY || tB.state != OS_TASK_READY) t4_errs++;
    if (os_scheduler_ready_count() != 3) t4_errs++;

    if (t4_errs == 0) {
        printf("PASS: Simultaneous Wake\n\n");
    } else {
        printf("FAIL: Simultaneous Wake\n\n");
        errors++;
    }

    // Test 5: Delay Zero
    os_scheduler_init();
    os_tick_init();
    os_task_create(&tA, "TA", dummy_task, NULL, 5, sA, sizeof(sA));
    os_task_delay(&tA, 0);
    
    if (tA.state == OS_TASK_READY && os_scheduler_ready_count() == 2 && os_delay_list_size() == 0) {
        printf("PASS: Delay Zero\n\n");
    } else {
        printf("FAIL: Delay Zero\n\n");
        errors++;
    }

    // Test 6: Random Regression (200)
    os_scheduler_init();
    os_tick_init();
    os_tcb_t tcbs[200];
    os_stack_t stacks[200][2048];
    os_tick_t expected_wakes[200];
    int t6_errs = 0;

    for (int i = 0; i < 200; i++) {
        os_task_create(&tcbs[i], "R", dummy_task, NULL, 5, stacks[i], sizeof(stacks[i]));
        os_tick_t delay = rand() % 1000 + 1; // 1 to 1000
        expected_wakes[i] = delay;
        os_task_delay(&tcbs[i], delay);
    }
    
    for (int t = 1; t <= 1000; t++) {
        os_tick_handler();
        for (int i = 0; i < 200; i++) {
            if (expected_wakes[i] == (os_tick_t)t) {
                if (tcbs[i].state != OS_TASK_READY) t6_errs++;
            } else if (expected_wakes[i] > (os_tick_t)t) {
                if (tcbs[i].state != OS_TASK_BLOCKED) t6_errs++;
            }
        }
    }
    
    if (os_delay_list_size() != 0 || os_scheduler_ready_count() != 201) t6_errs++;

    if (t6_errs == 0) {
        printf("PASS: Random Regression (200)\n");
    } else {
        printf("FAIL: Random Regression (200)\n");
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
