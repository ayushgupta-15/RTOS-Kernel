# RTOS Kernel Makefile

PORT ?= posix

BUILD_DIR = build

ifeq ($(PORT),posix)
CC = gcc
CFLAGS = -Wall -Wextra -Iinclude -Iport/posix -g
PORT_SRCS = port/posix/port_posix.c
TARGETS = validate
else ifeq ($(PORT),cortex_m4)
CC = arm-none-eabi-gcc
CFLAGS = -Wall -Wextra -Iinclude -Iport/cortex_m4 -g -mcpu=cortex-m3 -mthumb -O0 -DPORT_CORTEX_M4
LDFLAGS = -T port/cortex_m4/lm3s6965.ld -nostartfiles
PORT_SRCS = port/cortex_m4/port_cortex_m4.c port/cortex_m4/startup_arm.s port/cortex_m4/port_cortex_m4_asm.s
TARGETS = demo_arm demo1_queue demo2_periodic demo3_mutex
endif

SRCS = src/os_scheduler.c src/os_task.c src/os_list.c src/os_tick.c src/os_semaphore.c src/os_mutex.c src/os_queue.c src/os_mempool.c src/os_timer.c

all: $(TARGETS)

demo_arm: $(BUILD_DIR)/demo_arm.elf
demo1: $(BUILD_DIR)/demo1_queue.elf
demo2: $(BUILD_DIR)/demo2_periodic.elf
demo3: $(BUILD_DIR)/demo3_mutex.elf

$(BUILD_DIR)/demo_arm.elf: demo_arm.c $(SRCS) $(PORT_SRCS) | $(BUILD_DIR)
	$(CC) $(CFLAGS) $^ $(LDFLAGS) -o $@

$(BUILD_DIR)/demo1_queue.elf: demos/demo1_queue.c $(SRCS) $(PORT_SRCS) | $(BUILD_DIR)
	$(CC) $(CFLAGS) $^ $(LDFLAGS) -o $@

$(BUILD_DIR)/demo2_periodic.elf: demos/demo2_periodic.c $(SRCS) $(PORT_SRCS) | $(BUILD_DIR)
	$(CC) $(CFLAGS) $^ $(LDFLAGS) -o $@

$(BUILD_DIR)/demo3_mutex.elf: demos/demo3_mutex.c $(SRCS) $(PORT_SRCS) | $(BUILD_DIR)
	$(CC) $(CFLAGS) $^ $(LDFLAGS) -o $@

run_qemu_demo1: $(BUILD_DIR)/demo1_queue.elf
	qemu-system-arm -machine lm3s6965evb -nographic -kernel $<

run_qemu_demo2: $(BUILD_DIR)/demo2_periodic.elf
	qemu-system-arm -machine lm3s6965evb -nographic -kernel $<

run_qemu_demo3: $(BUILD_DIR)/demo3_mutex.elf
	qemu-system-arm -machine lm3s6965evb -nographic -kernel $<

run_qemu: $(BUILD_DIR)/demo_arm.elf
	qemu-system-arm -machine lm3s6965evb -nographic -kernel $<

test_config: $(BUILD_DIR)/test_config
	./$(BUILD_DIR)/test_config

$(BUILD_DIR)/test_config: tests/test_config.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $< -o $@

test_list: $(BUILD_DIR)/test_list
	./$(BUILD_DIR)/test_list

$(BUILD_DIR)/test_list: tests/test_list.c src/os_list.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $^ -o $@

test_scheduler: $(BUILD_DIR)/test_scheduler
	./$(BUILD_DIR)/test_scheduler

$(BUILD_DIR)/test_scheduler: tests/test_scheduler.c src/os_scheduler.c src/os_task.c src/os_list.c port/posix/port_posix.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $^ -o $@

test_tick: $(BUILD_DIR)/test_tick
	./$(BUILD_DIR)/test_tick

$(BUILD_DIR)/test_tick: tests/test_tick.c src/os_tick.c src/os_timer.c src/os_scheduler.c src/os_task.c src/os_list.c port/posix/port_posix.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $^ -o $@

test_context: $(BUILD_DIR)/test_context
	./$(BUILD_DIR)/test_context

$(BUILD_DIR)/test_context: tests/test_context.c src/os_scheduler.c src/os_task.c src/os_list.c port/posix/port_posix.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $^ -o $@

test_semaphore: $(BUILD_DIR)/test_semaphore
	./$(BUILD_DIR)/test_semaphore

$(BUILD_DIR)/test_semaphore: tests/test_semaphore.c src/os_semaphore.c src/os_scheduler.c src/os_task.c src/os_list.c port/posix/port_posix.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $^ -o $@

test_mutex: $(BUILD_DIR)/test_mutex
	./$(BUILD_DIR)/test_mutex

$(BUILD_DIR)/test_mutex: tests/test_mutex.c src/os_mutex.c src/os_semaphore.c src/os_scheduler.c src/os_task.c src/os_list.c port/posix/port_posix.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $^ -o $@

test_queue: $(BUILD_DIR)/test_queue
	./$(BUILD_DIR)/test_queue

$(BUILD_DIR)/test_queue: tests/test_queue.c src/os_queue.c src/os_semaphore.c src/os_scheduler.c src/os_task.c src/os_list.c port/posix/port_posix.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $^ -o $@

test_mempool: $(BUILD_DIR)/test_mempool
	./$(BUILD_DIR)/test_mempool

$(BUILD_DIR)/test_mempool: tests/test_mempool.c src/os_mempool.c src/os_semaphore.c src/os_scheduler.c src/os_task.c src/os_list.c port/posix/port_posix.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $^ -o $@

test_timer: $(BUILD_DIR)/test_timer
	./$(BUILD_DIR)/test_timer

$(BUILD_DIR)/test_timer: tests/test_timer.c src/os_timer.c src/os_tick.c src/os_scheduler.c src/os_task.c src/os_list.c port/posix/port_posix.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $^ -o $@

validate: test_config test_list test_scheduler test_tick test_context test_semaphore test_mutex test_queue test_mempool test_timer

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

clean:
	rm -rf $(BUILD_DIR)

.PHONY: all clean validate test_config test_list test_scheduler test_tick test_context test_semaphore test_mutex test_queue test_mempool test_timer run_qemu demo_arm
