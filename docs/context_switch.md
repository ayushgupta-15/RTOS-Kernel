# Cortex-M Context Switching

Context switching in the RTOS on an ARM Cortex-M architecture utilizes the **PendSV** (Pendable Service Call) exception. This separates context switching from hardware interrupts (like `SysTick`), ensuring that the kernel operates reliably without delaying time-critical interrupts.

The entire sequence leverages the Cortex-M hardware's automatic state preservation to minimize software overhead.

## The Context Switch Flow

```text
Running Task

↓

PendSV Exception

↓

Hardware pushes

R0-R3
R12
LR
PC
xPSR

↓

Software pushes

R4-R11

↓

Scheduler

↓

Software restores

R4-R11

↓

Hardware restores

PC

↓

New Task
```

## Why PendSV?
By design, `SysTick` will set the `PendSV` interrupt pending if a higher-priority task is awakened (e.g., a timer expired). The Cortex-M hardware delays the execution of the `PendSV` handler until all other higher-priority hardware interrupts have finished. This guarantees that context switches never interrupt actual hardware ISRs.
