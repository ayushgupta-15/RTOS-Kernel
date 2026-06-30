# Message Queues

Message queues allow safe, asynchronous inter-process communication between tasks by passing data by copy.

## Architecture

The queue contains a ring buffer and two separate wait lists: one for blocked senders, and one for blocked receivers.

```mermaid
graph TD
    subgraph Senders
        T1[Task 1]
        T2[Task 2]
    end

    subgraph Message Queue
        WaitSend[Wait Send List]
        RingBuffer[(Ring Buffer)]
        WaitRecv[Wait Recv List]
    end

    subgraph Receivers
        T3[Task 3]
        T4[Task 4]
    end

    T1 -- Send --> RingBuffer
    T2 -- Send Full (Block) --> WaitSend
    RingBuffer -- Receive --> T3
    WaitRecv -- Receive Empty (Block) <-- T4
```

## Behavior
* **Sending**: If the ring buffer is full, the calling task is removed from the ready queue and appended to the `Wait Send List`. It yields execution. When an item is popped by a receiver, the sender is awoken.
* **Receiving**: If the ring buffer is empty, the calling task is appended to the `Wait Recv List` and yields execution. When an item is pushed by a sender, the receiver is awoken.
* **Preemption**: Waking a blocked task (either a sender or receiver) will instantly trigger a context switch if the awoken task has a higher priority than the currently running task.
