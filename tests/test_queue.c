#include "os_queue.h"
#include "os_scheduler.h"
#include "os_task.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "os_semaphore.h"

extern void port_start_scheduler(void);

static os_tcb_t runner_tcb;
static os_stack_t runner_stack[1024];

static os_queue_t queue1;
static uint32_t queue1_buffer[5]; // Max 5 items of type uint32_t

static os_semaphore_t runner_sem;

static int fails = 0;

static void assert_test(bool condition, const char *msg) {
    if (!condition) {
        printf("FAIL: %s\n", msg);
        fails++;
    }
}

// ==========================================
// Test 1: Basic Send and Receive
// ==========================================
static void test_basic(void) {
    os_queue_init(&queue1, queue1_buffer, sizeof(uint32_t), 5);
    
    uint32_t data = 10;
    os_queue_send(&queue1, &data);
    data = 20;
    os_queue_send(&queue1, &data);
    
    uint32_t out;
    os_queue_receive(&queue1, &out);
    assert_test(out == 10, "Basic Receive 1");
    
    os_queue_receive(&queue1, &out);
    assert_test(out == 20, "Basic Receive 2");
    
    if (fails == 0) { printf("PASS: Basic Send/Receive\n\n"); fflush(stdout); }
}

// ==========================================
// Test 2: Blocking Send/Receive
// ==========================================
static os_tcb_t tcb_p1, tcb_c1;
static os_stack_t stack_p1[512], stack_c1[512];
static int p2_seq = 0;

static void task_producer(void *arg) {
    (void)arg;
    for (uint32_t i = 1; i <= 6; i++) {
        os_queue_send(&queue1, &i);
        p2_seq++;
    }
    // Blocked on 6th item until consumer takes one
}

static void task_consumer(void *arg) {
    (void)arg;
    uint32_t out;
    for (uint32_t i = 1; i <= 6; i++) {
        os_queue_receive(&queue1, &out);
        assert_test(out == i, "Consumer Order");
    }
    os_semaphore_post(&runner_sem);
}

// Adjust test_blocking for correct priority sequence:
// Runner is 15. We'll run the tests inside the runner.
static void run_blocking_test(void) {
    os_queue_init(&queue1, queue1_buffer, sizeof(uint32_t), 5);
    p2_seq = 0;
    
    // Runner creates P1 (11) and C1 (10).
    os_task_create(&tcb_p1, "P1", task_producer, NULL, 11, stack_p1, sizeof(stack_p1));
    os_task_create(&tcb_c1, "C1", task_consumer, NULL, 10, stack_c1, sizeof(stack_c1));
    
    os_semaphore_wait(&runner_sem);
    
    assert_test(p2_seq == 6, "Producer finished");
    if (fails == 0) { printf("PASS: Blocking Send/Receive\n\n"); fflush(stdout); }
}

// ==========================================
// Test 3: Receiver Blocking
// ==========================================
static os_tcb_t tcb_p2, tcb_c2;
static os_stack_t stack_p2[512], stack_c2[512];
static int c2_seq = 0;

static void task_consumer_empty(void *arg) {
    (void)arg;
    uint32_t out;
    for (uint32_t i = 1; i <= 3; i++) {
        os_queue_receive(&queue1, &out);
        assert_test(out == i, "Receiver Empty Order");
        c2_seq++;
    }
    os_semaphore_post(&runner_sem);
}

static void task_producer_delayed(void *arg) {
    (void)arg;
    uint32_t val;
    // Delay by yielding to let consumer block
    os_task_yield();
    
    val = 1; os_queue_send(&queue1, &val);
    val = 2; os_queue_send(&queue1, &val);
    val = 3; os_queue_send(&queue1, &val);
}

static void test_receiver_blocking(void) {
    os_queue_init(&queue1, queue1_buffer, sizeof(uint32_t), 5);
    c2_seq = 0;
    
    // C2 has higher priority, so it runs first and blocks immediately
    os_task_create(&tcb_c2, "C2", task_consumer_empty, NULL, 11, stack_c2, sizeof(stack_c2));
    os_task_create(&tcb_p2, "P2", task_producer_delayed, NULL, 10, stack_p2, sizeof(stack_p2));
    
    os_semaphore_wait(&runner_sem);
    
    assert_test(c2_seq == 3, "Consumer Blocked on Empty");
    if (fails == 0) { printf("PASS: Receiver Blocking\n\n"); fflush(stdout); }
}

// ==========================================
// Test 4: Regression
// ==========================================
static os_tcb_t tcb_rp, tcb_rc;
static os_stack_t stack_rp[1024], stack_rc[1024];
static uint32_t rx_sum = 0;
static uint32_t tx_sum = 0;
#define REGRESSION_ITERS 1000

static void task_reg_prod(void *arg) {
    (void)arg;
    for (uint32_t i = 1; i <= REGRESSION_ITERS; i++) {
        os_queue_send(&queue1, &i);
        tx_sum += i;
        if ((rand() % 10) == 0) os_task_yield();
    }
}

static void task_reg_cons(void *arg) {
    (void)arg;
    uint32_t out;
    for (uint32_t i = 1; i <= REGRESSION_ITERS; i++) {
        os_queue_receive(&queue1, &out);
        rx_sum += out;
        if ((rand() % 10) == 0) os_task_yield();
    }
    os_semaphore_post(&runner_sem);
}

static void test_regression(void) {
    os_queue_init(&queue1, queue1_buffer, sizeof(uint32_t), 5);
    rx_sum = 0;
    tx_sum = 0;
    
    os_task_create(&tcb_rp, "RP", task_reg_prod, NULL, 11, stack_rp, sizeof(stack_rp));
    os_task_create(&tcb_rc, "RC", task_reg_cons, NULL, 10, stack_rc, sizeof(stack_rc));
    
    os_semaphore_wait(&runner_sem);
    
    assert_test(rx_sum == tx_sum, "Regression Sum");
    if (fails == 0) { printf("PASS: Random Regression\n\n"); fflush(stdout); }
}

static void test_runner(void *arg) {
    (void)arg;
    os_semaphore_init(&runner_sem, 0);

    printf("--------------------------------\n");
    printf("Message Queue Tests\n");
    printf("--------------------------------\n\n");

    test_basic();
    run_blocking_test();
    test_receiver_blocking();
    test_regression();

    if (fails == 0) {
        printf("--------------------------------\n");
        printf("ALL TESTS PASSED\n");
        printf("--------------------------------\n");
    } else {
        printf("--------------------------------\n");
        printf("SOME TESTS FAILED: %d errors\n", fails);
        printf("--------------------------------\n");
    }
    
    exit(fails > 0 ? 1 : 0);
}

int main(void) {
    os_scheduler_init();
    os_task_create(&runner_tcb, "Runner", test_runner, NULL, 15, runner_stack, sizeof(runner_stack));
    port_start_scheduler();
    return 0;
}
