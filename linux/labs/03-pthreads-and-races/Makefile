CC := gcc
CFLAGS := -std=c11 -Wall -Wextra -Werror -O0 -g
PTHREAD_FLAGS := -pthread
BUILD_DIR := build
TARGET := $(BUILD_DIR)/bounded_queue
TSAN_TARGET := $(BUILD_DIR)/bounded_queue_tsan
RACE_TARGET := $(BUILD_DIR)/race_counter
RACE_TSAN_TARGET := $(BUILD_DIR)/race_counter_tsan
ATOMIC_TARGET := $(BUILD_DIR)/atomic_counter

.PHONY: all clean tsan

all: $(TARGET) $(RACE_TARGET) $(ATOMIC_TARGET)

$(TARGET): bounded_queue.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(PTHREAD_FLAGS) $< -o $@

$(TSAN_TARGET): bounded_queue.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(PTHREAD_FLAGS) -fsanitize=thread $< -o $@

$(RACE_TARGET): race_counter.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(PTHREAD_FLAGS) $< -o $@

$(RACE_TSAN_TARGET): race_counter.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(PTHREAD_FLAGS) -fsanitize=thread $< -o $@

$(ATOMIC_TARGET): atomic_counter.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(PTHREAD_FLAGS) $< -o $@

tsan: $(TSAN_TARGET) $(RACE_TSAN_TARGET)

$(BUILD_DIR):
	mkdir -p $@

clean:
	rm -rf $(BUILD_DIR)
