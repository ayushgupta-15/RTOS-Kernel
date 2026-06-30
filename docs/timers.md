# Software Timers

The RTOS supports both one-shot and periodic software timers. Timers are driven by the system tick and managed via a sorted intrusive linked list to guarantee fast $O(1)$ typical execution time and bounded worst-case $O(n)$ iteration during the system tick.

## Execution Context

> Timer callbacks execute in tick context and therefore must not perform blocking operations such as semaphore waits, queue receives, or delays. Long-running work should instead notify a worker task.

Executing callbacks within the tick interrupt simplifies the kernel architecture by removing the need for a separate heavy-weight Timer Daemon task, thereby eliminating unnecessary context switches and preserving low latency for time-critical callback routines.

## API Reference

### Initialization
```c
os_err_t os_timer_create(os_timer_t *timer, const char *name, os_tick_t period, bool is_periodic, os_timer_callback_t callback, void *arg);
```
Initializes a timer with the specified interval and callback. 

### Control
```c
os_err_t os_timer_start(os_timer_t *timer);
```
Starts or restarts the timer. It calculates the `expire_tick` and performs a priority insertion into the sorted active timer list.

```c
os_err_t os_timer_stop(os_timer_t *timer);
```
Removes the timer from the active list if it is running.
