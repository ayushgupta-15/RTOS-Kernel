#include <stdio.h>
#include <stdlib.h>
#include "port_posix.h"
#include "os_scheduler.h"
#include "os_task.h"
#include "os_mutex.h"
#include "os_semaphore.h"

#define STACK_SIZE 2048

static os_tcb_t runner_tcb;
static os_stack_t runner_stack[STACK_SIZE];

static int test_errors = 0;

static void kill_self(void) {
    os_task_block(os_scheduler_current(), OS_TASK_BLOCKED, NULL);
    os_task_yield();
}

// --- Test 1 & 3: Basic & Ownership ---
static os_mutex_t mtx1;
static int shared1 = 0;
static os_tcb_t tcb_w1;
static os_stack_t stack_w1[STACK_SIZE];

static void worker1(void *arg) {
    (void)arg;
    os_err_t err = os_mutex_unlock(&mtx1);
    if (err == OS_OK) shared1 = -1; // Should fail
    
    os_mutex_lock(&mtx1);
    shared1 = 1;
    err = os_mutex_unlock(&mtx1);
    kill_self();
}

// --- Test 3: Priority Inheritance ---
static os_mutex_t mtx3;
static volatile int step = 0;
static int p3_errs = 0;
static os_tcb_t t3_l, t3_m, t3_h;
static os_stack_t s3_l[STACK_SIZE], s3_m[STACK_SIZE], s3_h[STACK_SIZE];
static os_semaphore_t start_h_sem, start_m_sem, r_sem;

static void task_l(void *arg) {
    (void)arg;
    os_mutex_lock(&mtx3);
    step = 1;
    
    // Wake H. H (13) will preempt, try to lock mtx3, and block.
    // L (11) will be boosted to 13.
    os_semaphore_post(&start_h_sem);
    
    if (os_scheduler_current()->priority != 13) p3_errs++;
    step = 2;
    
    // Wake M (12). Since L is boosted to 13, M will NOT preempt!
    os_semaphore_post(&start_m_sem);
    
    // If M preempted us, it would change step to 5.
    // But it shouldn't!
    if (step != 2) p3_errs++;
    step = 3;
    
    // Unlock. H (13) will preempt!
    // After H finishes, M (12) runs.
    // Then L (restored to 11) resumes here.
    os_mutex_unlock(&mtx3);
    
    if (os_scheduler_current()->priority != 11) p3_errs++;
    if (step != 5) p3_errs++; // Both H and M should have run
    
    os_semaphore_post(&r_sem); // Done
    kill_self();
}

static void task_m(void *arg) {
    (void)arg;
    os_semaphore_wait(&start_m_sem);
    // M runs only after H is done and L has yielded/finished.
    // Wait, M runs after H finishes (since H is 13, M is 12).
    if (step != 4) p3_errs++; // H must run before M
    step = 5;
    kill_self();
}

static void task_h(void *arg) {
    (void)arg;
    os_semaphore_wait(&start_h_sem);
    os_mutex_lock(&mtx3);
    // When H gets the mutex, L has unlocked it.
    if (step != 3) p3_errs++; // L must be at step 3 when unlocking
    step = 4;
    os_mutex_unlock(&mtx3);
    kill_self();
}

// --- Test 4: Random Regression ---
static os_mutex_t rand_mtx;
static int rand_count = 0;
static os_tcb_t tcb_rand;
static os_stack_t stack_rand[STACK_SIZE];

static void rand_worker(void *arg) {
    (void)arg;
    for(int i = 0; i < 1000; i++) {
        os_mutex_lock(&rand_mtx);
        rand_count++;
        os_mutex_unlock(&rand_mtx);
    }
    kill_self();
}

// --- Runner Task ---
static void test_runner(void *arg) {
    (void)arg;

    // Test 1: Basic Lock & Ownership
    os_mutex_init(&mtx1);
    os_mutex_lock(&mtx1);
    os_task_create(&tcb_w1, "W1", worker1, NULL, 11, stack_w1, sizeof(stack_w1));
    
    os_task_yield();
    
    if (shared1 != -1) {
        printf("PASS: Ownership\n\n");
    } else {
        printf("FAIL: Ownership\n\n");
        test_errors++;
    }
    
    os_mutex_unlock(&mtx1);
    os_task_yield();
    
    if (shared1 == 1) {
        printf("PASS: Basic Lock\n\n");
    } else {
        printf("FAIL: Basic Lock\n\n");
        test_errors++;
    }

    // Test 2: Recursive Lock
    os_mutex_lock(&mtx1);
    os_err_t err_rec = os_mutex_lock(&mtx1);
    if (err_rec == OS_OK && mtx1.lock_count == 2) {
        os_mutex_unlock(&mtx1);
        os_mutex_unlock(&mtx1);
        if (mtx1.lock_count == 0 && mtx1.owner == NULL) {
            printf("PASS: Unlock (Recursive)\n\n");
        } else {
            printf("FAIL: Unlock (Recursive state wrong)\n\n");
            test_errors++;
        }
    } else {
        printf("FAIL: Unlock (Recursive) err=%d, count=%d\n\n", err_rec, mtx1.lock_count);
        test_errors++;
    }

    // Test 3: Priority Inheritance
    os_mutex_init(&mtx3);
    os_semaphore_init(&r_sem, 0);
    os_semaphore_init(&start_h_sem, 0);
    os_semaphore_init(&start_m_sem, 0);
    
    os_task_create(&t3_h, "H", task_h, NULL, 13, s3_h, sizeof(s3_h));
    os_task_create(&t3_m, "M", task_m, NULL, 12, s3_m, sizeof(s3_m));
    os_task_create(&t3_l, "L", task_l, NULL, 11, s3_l, sizeof(s3_l));
    
    os_semaphore_wait(&r_sem);
    
    if (p3_errs == 0) {
        printf("PASS: Priority Inheritance\n\n");
    } else {
        printf("FAIL: Priority Inheritance (%d errs)\n\n", p3_errs);
        test_errors++;
    }

    // Test 4: Random Regression
    os_mutex_init(&rand_mtx);
    os_task_create(&tcb_rand, "Rand", rand_worker, NULL, 11, stack_rand, sizeof(stack_rand));
    
    os_task_yield();
    
    for(int i = 0; i < 1000; i++) {
        os_mutex_lock(&rand_mtx);
        rand_count++;
        os_mutex_unlock(&rand_mtx);
        os_task_yield();
    }
    
    for(int i = 0; i < 10; i++) os_task_yield();
    
    if (rand_count == 2000) {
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
    printf("Mutex Tests\n");
    printf("--------------------------------\n\n");

    port_init();
    os_scheduler_init();

    os_task_create(&runner_tcb, "Runner", test_runner, NULL, 10, runner_stack, sizeof(runner_stack));

    port_start_scheduler();

    return 0;
}
