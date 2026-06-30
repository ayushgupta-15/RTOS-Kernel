CC = gcc
CFLAGS = -Wall -Wextra -Iinclude -g

BUILD_DIR = build

.PHONY: all clean test_config validate

all:
	@echo "Please specify a target to build (e.g., make test_config)"

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

test_config: $(BUILD_DIR)/test_config
	./$(BUILD_DIR)/test_config

$(BUILD_DIR)/test_config: tests/test_config.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $< -o $@

validate: test_config

clean:
	rm -rf $(BUILD_DIR)
