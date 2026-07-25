#include <stdio.h>
#include <stdlib.h>
#include "port_posix.h"
#include "os_scheduler.h"
#include "os_task.h"
#include "os_semaphore.h"

#define STACK_SIZE 2048

static os_tcb_t runner_tcb;
static os_stack_t runner_stack[STACK_SIZE];

static int test_errors = 0;

// Helper to kill a task
static void kill_self(void) {
    os_task_block(os_scheduler_current(), OS_TASK_BLOCKED, NULL);
    os_task_yield();
}

// --- Test 1: Binary ---
static os_semaphore_t sem1;
static int shared1 = 0;
static os_tcb_t tcb1;
static os_stack_t stack1[STACK_SIZE];

static void worker1(void *arg) {
    (void)arg;
    shared1 = 1;
    os_semaphore_post(&sem1);
    kill_self();
}

// --- Test 2: Counting ---
static os_semaphore_t sem2;
static int shared2 = 0;
static os_tcb_t tcb2;
static os_stack_t stack2[STACK_SIZE];

static void worker2(void *arg) {
    (void)arg;
    shared2 = 1;
    os_semaphore_post(&sem2);
    kill_self();
}

// --- Test 3: Producer Consumer ---
static os_semaphore_t empty_sem;
static os_semaphore_t full_sem;
static os_semaphore_t done_sem;
static int buffer = 0;
static os_tcb_t tcb_prod, tcb_cons;
static os_stack_t stack_prod[STACK_SIZE], stack_cons[STACK_SIZE];
static int prod_cons_ok = 1;

static void producer(void *arg) {
    (void)arg;
    for (int i = 0; i < 5; i++) {
        os_semaphore_wait(&empty_sem);
        buffer = i + 1;
        os_semaphore_post(&full_sem);
    }
    kill_self();
}

static void consumer(void *arg) {
    (void)arg;
    for (int i = 0; i < 5; i++) {
        os_semaphore_wait(&full_sem);
        if (buffer != i + 1) prod_cons_ok = 0;
        os_semaphore_post(&empty_sem);
    }
    os_semaphore_post(&done_sem);
    kill_self();
}

// --- Test 4: Priority Wakeup ---
static os_semaphore_t prio_sem;
static int wake_order[3];
static int wake_idx = 0;
static os_tcb_t tcb_p1, tcb_p2, tcb_p3;
static os_stack_t stack_p1[STACK_SIZE], stack_p2[STACK_SIZE], stack_p3[STACK_SIZE];

static void prio_worker(void *arg) {
    int id = (int)(uintptr_t)arg;
    os_semaphore_wait(&prio_sem);
    wake_order[wake_idx++] = id;
    kill_self();
}

// --- Test 5: Random Regression ---
static os_semaphore_t rand_sem;
static int rand_count = 0;
static os_tcb_t tcb_rand;
static os_stack_t stack_rand[STACK_SIZE];

static void rand_worker(void *arg) {
    (void)arg;
    for(int i = 0; i < 1000; i++) {
        os_semaphore_wait(&rand_sem);
        rand_count++;
    }
    kill_self();
}

// --- Runner Task ---
static void test_runner(void *arg) {
    (void)arg;

    // Test 1: Binary Semaphore
    os_semaphore_init(&sem1, 0);
    os_task_create(&tcb1, "W1", worker1, NULL, 11, stack1, sizeof(stack1));
    // Preempts! W1 runs, posts sem1, kills self, we resume.
    os_semaphore_wait(&sem1); // Should not block because sem1 is 1 now.
    
    // Wait, the test above doesn't block the runner on wait.
    // Let's reset sem1 to 0 and create W1 at lower priority so runner blocks.
    os_semaphore_init(&sem1, 0);
    shared1 = 0;
    os_task_create(&tcb1, "W1_low", worker1, NULL, 5, stack1, sizeof(stack1));
    os_semaphore_wait(&sem1); // Runner (prio 10) blocks. W1 (5) runs, posts sem1, runner wakes!
    if (shared1 == 1) {
        printf("PASS: Binary\n\n");
    } else {
        printf("FAIL: Binary\n\n");
        test_errors++;
    }

    // Test 2: Counting Semaphore
    os_semaphore_init(&sem2, 3);
    os_semaphore_wait(&sem2);
    os_semaphore_wait(&sem2);
    os_semaphore_wait(&sem2);
    os_task_create(&tcb2, "W2", worker2, NULL, 5, stack2, sizeof(stack2));
    os_semaphore_wait(&sem2); // Blocks
    if (shared2 == 1) {
        printf("PASS: Counting\n\n");
    } else {
        printf("FAIL: Counting\n\n");
        test_errors++;
    }

    // Test 3: Producer Consumer
    os_semaphore_init(&empty_sem, 1); // Buffer size 1
    os_semaphore_init(&full_sem, 0);
    os_semaphore_init(&done_sem, 0);
    os_task_create(&tcb_prod, "Prod", producer, NULL, 6, stack_prod, sizeof(stack_prod));
    os_task_create(&tcb_cons, "Cons", consumer, NULL, 7, stack_cons, sizeof(stack_cons));
    os_semaphore_wait(&done_sem); // Runner waits until consumer is done
    if (prod_cons_ok) {
        printf("PASS: Producer Consumer\n\n");
    } else {
        printf("FAIL: Producer Consumer\n\n");
        test_errors++;
    }

    // Test 4: Priority Wakeup
    os_semaphore_init(&prio_sem, 0);
    os_task_create(&tcb_p1, "P1", prio_worker, (void*)11, 11, stack_p1, sizeof(stack_p1));
    os_task_create(&tcb_p2, "P2", prio_worker, (void*)13, 13, stack_p2, sizeof(stack_p2));
    os_task_create(&tcb_p3, "P3", prio_worker, (void*)12, 12, stack_p3, sizeof(stack_p3));
    
    // Yield to let higher priority tasks run and block on the semaphore
    os_task_yield();
    
    os_semaphore_post(&prio_sem); // Wakes 13
    os_semaphore_post(&prio_sem); // Wakes 12
    os_semaphore_post(&prio_sem); // Wakes 11
    
    if (wake_order[0] == 13 && wake_order[1] == 12 && wake_order[2] == 11) {
        printf("PASS: Priority Wakeup\n\n");
    } else {
        printf("FAIL: Priority Wakeup (got %d %d %d)\n\n", wake_order[0], wake_order[1], wake_order[2]);
        test_errors++;
    }

    // Test 5: Random Regression
    os_semaphore_init(&rand_sem, 0);
    os_task_create(&tcb_rand, "Rand", rand_worker, NULL, 11, stack_rand, sizeof(stack_rand));
    
    // Yield to let rand_worker run and block on rand_sem
    os_task_yield();
    
    for (int i = 0; i < 1000; i++) {
        os_semaphore_post(&rand_sem);
    }
    
    if (rand_count == 1000) {
        printf("PASS: Random Regression\n\n");
    } else {
        printf("FAIL: Random Regression (got %d)\n\n", rand_count);
        test_errors++;
    }

    printf("--------------------------------\n");
    if (test_errors == 0) {
        printf("ALL TESTS PASSED\n");
    } else {
        printf("SOME TESTS FAILED: %d errors\n", test_errors);
    }
    printf("--------------------------------\n");

    exit(test_errors > 0 ? 1 : 0);
}

int main(void) {
    printf("--------------------------------\n");
    printf("Semaphore Tests\n");
    printf("--------------------------------\n\n");

    port_init();
    os_scheduler_init();

    // Create runner task at priority 10
    os_task_create(&runner_tcb, "Runner", test_runner, NULL, 10, runner_stack, sizeof(runner_stack));

    port_start_scheduler();

    return 0;
}
