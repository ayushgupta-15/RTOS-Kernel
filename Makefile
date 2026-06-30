CC = gcc
CFLAGS = -Wall -Wextra -Iinclude -Iport/posix -g

BUILD_DIR = build

.PHONY: all clean test_config test_list test_scheduler test_tick validate

all:
	@echo "Please specify a target to build (e.g., make test_config)"

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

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

clean:
	rm -rf $(BUILD_DIR)
