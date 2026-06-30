# Memory Pool Allocator

To prevent fragmentation and non-deterministic behavior associated with a traditional heap (e.g., `malloc()`), the RTOS uses fixed-size memory pools.

## Intrusive Free List Architecture

The memory pool utilizes an intrusive singly-linked list to track free blocks. The pointers to the next free block are stored *inside* the free blocks themselves, resulting in **zero external metadata overhead**.

```mermaid
graph LR
    subgraph Memory Pool Buffer
        Block0[Block 0<br/>Next: Block 1]
        Block1[Block 1<br/>Next: Block 2]
        Block2[Block 2<br/>Next: Block 3]
        Block3[Block 3<br/>Next: NULL]
    end

    PoolHead[Pool Head] --> Block0
    Block0 --> Block1
    Block1 --> Block2
    Block2 --> Block3
```

## Memory Poisoning

When compiled with `OS_DEBUG`, the allocator aggressively poisons memory to help catch use-after-free and uninitialized memory bugs:
* **`0xCD`** is written to freshly allocated memory.
* **`0xEF`** is written to memory immediately after it is freed (except for the first 4 bytes used for the free list pointer).
