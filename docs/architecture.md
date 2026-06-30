# RTOS Architecture

The kernel is structured in a layered, modular architecture. This separation of concerns ensures that the platform-agnostic scheduling and synchronization primitives remain isolated from the hardware-specific context switching and tick generation mechanisms.

```mermaid
graph TD
    subgraph Application Layer
        App[User Applications / Demos]
    end

    subgraph OS Services
        Timer[Software Timers]
        MemPool[Memory Pool Allocator]
    end

    subgraph Synchronization
        Sem[Semaphores]
        Mutex[Mutexes]
        Queue[Message Queues]
    end

    subgraph Kernel Core
        Sched[Priority Scheduler]
        Delay[Delay Queue]
        Task[Task State Engine]
    end

    subgraph Port Abstraction
        PortAPI[Port API]
        POSIX[POSIX Port<br>ucontext]
        ARM[Cortex-M4 Port<br>PendSV/SysTick]
    end

    App --> Timer
    App --> MemPool
    App --> Sem
    App --> Mutex
    App --> Queue
    App --> Sched

    Timer --> Delay
    Sem --> Task
    Mutex --> Task
    Queue --> Task

    Task --> Sched
    Sched --> PortAPI

    PortAPI --> POSIX
    PortAPI --> ARM
```
