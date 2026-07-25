#ifndef OS_CONFIG_H
#define OS_CONFIG_H

// NOTE: task/semaphore/mutex/queue/timer counts are NOT capped by this kernel -
// every os_*_t object is a plain struct the caller places wherever it wants
// (static storage, stack, etc.), and the scheduler's ready queues are
// intrusive linked lists with no fixed-size backing array. MAX_SEMAPHORES,
// MAX_MUTEXES, MAX_QUEUES, and MAX_TIMERS below are currently unused
// constants, not enforced limits.
//
// OS_DEBUG_VALIDATE_MAX_TASKS is the one exception worth calling out
// specifically: it is NOT a system-wide task limit either. It only sizes a
// scratch buffer used by os_scheduler_validate() (src/os_scheduler.c) to
// detect duplicate tasks across ready queues under OS_DEBUG builds.
// Duplicate-detection silently stops checking once more than this many
// tasks are ready simultaneously - it does not fail, it just stops
// catching that specific class of bug past this many concurrently-ready
// tasks. Real workloads (see tests/test_tick.c's 200-task regression) run
// with far more tasks than this without issue; only the debug assertion's
// coverage is capped.
#define OS_DEBUG_VALIDATE_MAX_TASKS 8

#define MAX_PRIORITIES      32
#define STACK_SIZE_DEFAULT  512
#define TICK_RATE_HZ        1000
#define MAX_SEMAPHORES      8
#define MAX_MUTEXES         8
#define MAX_QUEUES          8
#define MAX_TIMERS          8
#define MEMPOOL_BLOCK_SIZE  32
#define MEMPOOL_NUM_BLOCKS  16

#endif // OS_CONFIG_H
