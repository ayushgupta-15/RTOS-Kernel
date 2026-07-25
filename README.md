# RTOS Kernel

[![RTOS Kernel CI](https://github.com/ayushgupta-15/RTOS-Kernel/actions/workflows/ci.yml/badge.svg)](https://github.com/ayushgupta-15/RTOS-Kernel/actions/workflows/ci.yml)
![Platform](https://img.shields.io/badge/platform-POSIX%20%7C%20ARM%20Cortex--M4-blue)

A strictly priority-based, preemptive Real-Time Operating System kernel written in C. This project features a robust synchronization portfolio, deterministic memory management, and a clean hardware abstraction layer. It natively supports both POSIX (for rapid development and testing) and bare-metal ARM Cortex-M4 architectures.

## Table of Contents
* [Architecture](#architecture)
* [Features](#features)
* [Demos & Hardware Port](#demos--hardware-port)
* [Build Instructions](#build-instructions)
* [Documentation](#documentation)

## Architecture
The RTOS is designed with a layered abstraction that entirely separates the core scheduling logic from hardware-dependent exception handling (like ARM's `PendSV` and `SysTick`). 

![Architecture Diagram](docs/architecture.md)

## Features

### Scheduler
* O(1) Bitmap-based Priority Scheduling
* Preemptive Context Switching
* Round-Robin across equal priorities
* Cooperative yields

### Synchronization & IPC
* **Semaphores**: Binary and Counting
* **Mutexes**: Recursive locking with single-level Priority Inheritance (to prevent priority inversion — see [Known Limitations](#known-limitations))
* **Message Queues**: Ring-buffer backed, fully blocking

### Timers & Memory
* **Software Timers**: Managed via an O(n) intrusive sorted list; executes in `Tick` context for deterministic low-latency.
* **Memory Pools**: Intrusive, zero-external-overhead allocator offering $O(1)$ block allocation. Implements memory poisoning (`0xCD` on alloc, `0xEF` on free) to detect use-after-free conditions.

### Validation & Quality
The kernel ships with an exhaustive suite of self-tests. Running `make validate` performs structural state assertions, simultaneous wake regressions, priority inversion resolutions, and randomized fuzzing of delay queues—testing over 200 tasks interacting simultaneously.

## Demos & Hardware Port

The kernel is ported to ARM Cortex-M4, utilizing `PendSV` for exception-based context switches and `SysTick` for kernel timing. Preemption works cleanly alongside hardware interrupts.

### Demo 1: Producer-Consumer (Queue)
A low-priority Producer task streams messages to a high-priority Consumer task via an `os_queue_t`.

### Demo 2: Periodic Tasks
Three distinct tasks wake asynchronously at 100ms, 500ms, and 1000ms intervals, preempting each other flawlessly.

### Demo 3: Priority Inheritance
A demonstration of resolving unbounded priority inversion. A LOW priority task holds a Mutex. A HIGH priority task blocks on it. LOW inherits HIGH's priority to preempt a greedy MED priority task, releases the Mutex, and HIGH resumes immediately.

## Build Instructions

### Native POSIX Testing
To build and run the regression validation suite natively on your host machine:
```bash
make clean
PORT=posix CFLAGS="-DOS_DEBUG" make validate
```

### ARM Cortex-M4 / QEMU
To build for ARM and run under the QEMU emulator:
```bash
make clean
# Build and run the Priority Inheritance Demo
PORT=cortex_m4 make demo3
make run_qemu_demo3
```
*Note: Requires `gcc-arm-none-eabi` and `qemu-system-arm`.*

## Documentation
Dive deeper into the subsystem architectures:
- [Scheduler & Task Engine](docs/scheduler.md)
- [Context Switching & PendSV](docs/context_switch.md)
- [Message Queues](docs/queue.md)
- [Memory Pool Allocator](docs/mempool.md)
- [Software Timers](docs/timers.md)

## Known Limitations

Stated explicitly rather than left implied:

- **Priority inheritance is single-level, not transitive.** `os_mutex_lock()` (`src/os_mutex.c`) boosts a mutex's *immediate* owner to the blocked task's priority. If that owner is itself blocked waiting on a *different* mutex held by a lower-priority task, the boost does not chain through to that second owner — a multi-hop priority inversion across nested mutexes is not resolved. This is a reasonable, common scope decision for a small RTOS (many production kernels ship exactly this), but it is a real constraint: don't rely on this kernel to resolve priority inversion across a chain of nested mutex dependencies.
- **`OS_DEBUG_VALIDATE_MAX_TASKS`** (`include/os_config.h`) is not a system-wide task count limit — the kernel itself has no fixed cap on the number of tasks, semaphores, mutexes, queues, or timers (they're all just structs the caller owns, and the scheduler's ready queues are unbounded intrusive linked lists). It only sizes a scratch buffer inside the `OS_DEBUG`-only `os_scheduler_validate()` duplicate-detection check; past that many concurrently-ready tasks, that specific debug assertion silently stops checking for duplicates (it does not fail or warn). See the comment in `os_config.h` for detail.
