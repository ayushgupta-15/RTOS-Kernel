#include "os_mempool.h"
#include "os_scheduler.h"
#include "os_task.h"
#include "os_semaphore.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern void port_start_scheduler(void);

static os_tcb_t runner_tcb;
static os_stack_t runner_stack[1024];
static os_semaphore_t runner_sem;

static os_mempool_t pool1;
static uint32_t pool1_buffer[32]; // 32 uint32_t = 128 bytes. Block size 16 = 8 blocks.

static int fails = 0;

static void assert_test(bool condition, const char *msg) {
    if (!condition) {
        printf("FAIL: %s\n", msg);
        fails++;
    }
}

// ==========================================
// Test 1: Basic Alloc/Free & Bounds Check
// ==========================================
static void test_basic(void) {
    os_mempool_init(&pool1, pool1_buffer, 16, 8);
    
    assert_test(pool1.free_count == 8, "Init Count");
    
    void *b1, *b2;
    os_err_t err = os_mempool_alloc(&pool1, &b1);
    assert_test(err == OS_OK && b1 != NULL, "Alloc 1");
    assert_test(pool1.free_count == 7, "Count after Alloc 1");
    
    err = os_mempool_alloc(&pool1, &b2);
    assert_test(err == OS_OK && b2 != NULL && b2 != b1, "Alloc 2");
    assert_test(pool1.free_count == 6, "Count after Alloc 2");
    
    err = os_mempool_free(&pool1, b1);
    assert_test(err == OS_OK, "Free 1");
    assert_test(pool1.free_count == 7, "Count after Free 1");
    
    // Test bounds check (invalid pointers)
    void *invalid1 = (char *)pool1_buffer - 16;
    void *invalid2 = (char *)pool1_buffer + 128; // Past end
    void *invalid3 = (char *)pool1_buffer + 8; // Not aligned
    
    assert_test(os_mempool_free(&pool1, invalid1) == OS_ERR_INVALID, "Free out of bounds (low)");
    assert_test(os_mempool_free(&pool1, invalid2) == OS_ERR_INVALID, "Free out of bounds (high)");
    assert_test(os_mempool_free(&pool1, invalid3) == OS_ERR_INVALID, "Free unaligned");
    
    err = os_mempool_free(&pool1, b2);
    assert_test(err == OS_OK, "Free 2");
    assert_test(pool1.free_count == 8, "Count after Free 2");
    
    if (fails == 0) { printf("PASS: Basic Alloc/Free\n\n"); fflush(stdout); }
}

// ==========================================
// Test 2: Blocking Alloc (Consumer waits for Producer to free)
// ==========================================
static os_tcb_t tcb_p1, tcb_c1;
static os_stack_t stack_p1[512], stack_c1[512];
static int alloc_seq = 0;
static void *held_blocks[8];

static void task_allocator(void *arg) {
    (void)arg;
    void *block;
    for (int i = 0; i < 9; i++) {
        os_mempool_alloc(&pool1, &block);
        if (i < 8) {
            held_blocks[i] = block;
        }
        alloc_seq++;
    }
    os_semaphore_post(&runner_sem);
}

static void task_freer(void *arg) {
    (void)arg;
    os_task_yield(); // Let allocator run and block on the 9th allocation
    
    // Allocator is blocked. Free one block!
    os_mempool_free(&pool1, held_blocks[0]);
    // Allocator should wake up, allocate it, and finish!
}

static void test_blocking(void) {
    os_mempool_init(&pool1, pool1_buffer, 16, 8);
    alloc_seq = 0;
    
    // Allocator (Priority 11) will grab all 8, block on 9th.
    os_task_create(&tcb_p1, "Allocator", task_allocator, NULL, 11, stack_p1, sizeof(stack_p1));
    os_task_create(&tcb_c1, "Freer", task_freer, NULL, 10, stack_c1, sizeof(stack_c1));
    
    os_semaphore_wait(&runner_sem);
    
    assert_test(alloc_seq == 9, "Allocator finished 9 allocations");
    if (fails == 0) { printf("PASS: Blocking Allocation\n\n"); fflush(stdout); }
}

// ==========================================
// Test 3: Priority Wakeup
// ==========================================
static os_tcb_t tcb_w_h, tcb_w_m, tcb_w_l;
static os_stack_t stack_w_h[512], stack_w_m[512], stack_w_l[512];
static int wake_order = 0;
static int w_h_order = 0, w_m_order = 0, w_l_order = 0;
static void *shared_block = NULL;



static void task_waiter_clean(void *arg) {
    os_priority_t p = (os_priority_t)(uintptr_t)arg;
    void *block;
    os_mempool_alloc(&pool1, &block);
    
    wake_order++;
    if (p == 13) w_h_order = wake_order;
    if (p == 12) w_m_order = wake_order;
    if (p == 11) w_l_order = wake_order;
    
    os_mempool_free(&pool1, block);
    os_semaphore_post(&runner_sem);
}

static void test_priority_wakeup_clean(void) {
    os_mempool_init(&pool1, pool1_buffer, 128, 1); // Only 1 block!
    wake_order = 0;
    w_h_order = 0;
    w_m_order = 0;
    w_l_order = 0;
    
    os_mempool_alloc(&pool1, &shared_block);
    
    os_task_create(&tcb_w_m, "WM", task_waiter_clean, (void *)(uintptr_t)12, 12, stack_w_m, sizeof(stack_w_m));
    os_task_create(&tcb_w_l, "WL", task_waiter_clean, (void *)(uintptr_t)11, 11, stack_w_l, sizeof(stack_w_l));
    os_task_create(&tcb_w_h, "WH", task_waiter_clean, (void *)(uintptr_t)13, 13, stack_w_h, sizeof(stack_w_h));
    
    // Let them run and block. Since runner is 15, we must yield.
    // But if we yield, they just block. Runner resumes.
    os_task_yield();
    
    // Free the block.
    // Since H (13), M (12), L (11) are waiting. H gets unblocked.
    // H will preempt Runner? No, Runner is 15.
    // H is put in ready queue.
    os_mempool_free(&pool1, shared_block);
    
    // Now wait for all 3 to finish.
    os_semaphore_wait(&runner_sem); // H finishes
    os_semaphore_wait(&runner_sem); // M finishes
    os_semaphore_wait(&runner_sem); // L finishes
    
    assert_test(w_h_order == 1, "High priority woke first");
    assert_test(w_m_order == 2, "Med priority woke second");
    assert_test(w_l_order == 3, "Low priority woke third");
    
    if (fails == 0) { printf("PASS: Priority Wakeup\n\n"); fflush(stdout); }
}


static void test_runner(void *arg) {
    (void)arg;
    os_semaphore_init(&runner_sem, 0);

    printf("--------------------------------\n");
    printf("Memory Pool Tests\n");
    printf("--------------------------------\n\n");

    test_basic();
    test_blocking();
    test_priority_wakeup_clean();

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
