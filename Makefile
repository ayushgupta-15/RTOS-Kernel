CC = gcc
CFLAGS = -Wall -Wextra -Iinclude -g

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

$(BUILD_DIR)/test_scheduler: tests/test_scheduler.c src/os_scheduler.c src/os_task.c src/os_list.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $^ -o $@

test_tick: $(BUILD_DIR)/test_tick
	./$(BUILD_DIR)/test_tick

$(BUILD_DIR)/test_tick: tests/test_tick.c src/os_tick.c src/os_scheduler.c src/os_task.c src/os_list.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $^ -o $@

validate: test_config test_list test_scheduler test_tick

clean:
	rm -rf $(BUILD_DIR)
