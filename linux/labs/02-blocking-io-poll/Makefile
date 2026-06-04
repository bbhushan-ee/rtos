CC := gcc
CFLAGS := -std=c11 -Wall -Wextra -Werror -O0 -g
BUILD_DIR := build
TARGET := $(BUILD_DIR)/poll_stdin

.PHONY: all clean

all: $(TARGET)

$(TARGET): poll_stdin.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $< -o $@

$(BUILD_DIR):
	mkdir -p $@

clean:
	rm -rf $(BUILD_DIR)
