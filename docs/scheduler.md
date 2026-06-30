# Scheduler Flow

The RTOS features a strict priority-based, preemptive scheduler. It maintains an array of ready queues (one for each priority level) and an O(1) bitmap to quickly identify the highest-priority queue containing active tasks.

## State Transitions

```mermaid
stateDiagram-v2
    [*] --> READY : os_task_create()
    
    READY --> RUNNING : Scheduler selects task
    RUNNING --> READY : Preempted or os_task_yield()
    
    RUNNING --> BLOCKED : os_task_delay() or Wait on Object
    BLOCKED --> READY : Timeout or Object Available
    
    RUNNING --> [*] : Task Exits
```

## Scheduling Algorithm (O(1))

1. **Find Highest Priority**: The scheduler uses a 32-bit `ready_bitmap` and a compiler intrinsic (e.g., `__builtin_clz`) to locate the highest bit set in a single cycle.
2. **Select Task**: It retrieves the head of the ready queue for that priority level.
3. **Round-Robin**: When a task yields, it is appended to the *back* of its priority queue. The next time that priority level is scheduled, the next task in line executes.
4. **Strict Invariant**: A task must be removed from the ready queue before entering the `RUNNING` state.
