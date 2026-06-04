CC := gcc
CFLAGS := -std=c11 -Wall -Wextra -Werror -O0 -g
BUILD_DIR := build
TARGET := $(BUILD_DIR)/syscall_probe
NO_PIE_TARGET := $(BUILD_DIR)/syscall_probe_nopie

.PHONY: all clean

all: $(TARGET)

$(TARGET): syscall_probe.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $< -o $@

$(NO_PIE_TARGET): syscall_probe.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -no-pie $< -o $@

$(BUILD_DIR):
	mkdir -p $@

clean:
	rm -rf $(BUILD_DIR)
