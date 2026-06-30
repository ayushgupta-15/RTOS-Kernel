#include "os_timer.h"
#include "os_tick.h"
#include "os_scheduler.h"
#include "os_task.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern void port_start_scheduler(void);

static os_tcb_t runner_tcb;
static os_stack_t runner_stack[1024];

static int fails = 0;

static void assert_test(bool condition, const char *msg) {
    if (!condition) {
        printf("FAIL: %s\n", msg);
        fails++;
    }
}

static os_timer_t timer1, timer2;
static int timer1_cb_count = 0;
static int timer2_cb_count = 0;
static os_tick_t last_timer1_tick = 0;

static void timer1_callback(os_timer_t *timer, void *arg) {
    (void)timer;
    (void)arg;
    timer1_cb_count++;
    last_timer1_tick = os_tick_get();
}

static void timer2_callback(os_timer_t *timer, void *arg) {
    (void)timer;
    (void)arg;
    timer2_cb_count++;
}

static void test_one_shot(void) {
    timer1_cb_count = 0;
    os_timer_create(&timer1, "T1", 5, false, timer1_callback, NULL);
    os_timer_start(&timer1);
    
    // Simulate 4 ticks
    for (int i = 0; i < 4; i++) {
        os_tick_handler();
    }
    assert_test(timer1_cb_count == 0, "Timer 1 not expired yet");
    
    // Simulate 5th tick
    os_tick_handler();
    assert_test(timer1_cb_count == 1, "Timer 1 expired");
    assert_test(last_timer1_tick == 5, "Timer 1 expire tick correct");
    
    // Simulate more ticks, should not fire again
    for (int i = 0; i < 5; i++) {
        os_tick_handler();
    }
    assert_test(timer1_cb_count == 1, "Timer 1 one-shot did not repeat");
    
    if (fails == 0) { printf("PASS: One-Shot Timer\n\n"); fflush(stdout); }
}

static void test_periodic(void) {
    timer2_cb_count = 0;
    
    os_timer_create(&timer2, "T2", 3, true, timer2_callback, NULL);
    os_timer_start(&timer2);
    
    for (int i = 0; i < 10; i++) {
        os_tick_handler();
    }
    
    // 10 ticks later. Period is 3. It should fire at start_tick + 3, 6, 9.
    // So 3 times.
    assert_test(timer2_cb_count == 3, "Timer 2 periodic fired correct times");
    
    os_timer_stop(&timer2);
    
    for (int i = 0; i < 5; i++) {
        os_tick_handler();
    }
    
    assert_test(timer2_cb_count == 3, "Timer 2 stopped correctly");
    
    if (fails == 0) { printf("PASS: Periodic Timer\n\n"); fflush(stdout); }
}

static void test_runner(void *arg) {
    (void)arg;
    
    // Manually run tests by pumping the tick handler since we are running it from a task context
    // In a real system, a hardware timer ISR would call os_tick_handler.
    
    printf("--------------------------------\n");
    printf("Software Timer Tests\n");
    printf("--------------------------------\n\n");

    test_one_shot();
    test_periodic();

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
    os_tick_init(); // which also calls os_timer_init
    os_task_create(&runner_tcb, "Runner", test_runner, NULL, 15, runner_stack, sizeof(runner_stack));
    port_start_scheduler();
    return 0;
}
