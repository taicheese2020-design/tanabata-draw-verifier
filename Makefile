CC ?= cc
CFLAGS ?= -std=c17 -Wall -Wextra -Werror -pedantic
BUILD_DIR := build

.PHONY: all test mac commitment-tool clean

all: test mac commitment-tool

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

test: $(BUILD_DIR)
	$(CC) $(CFLAGS) -Wno-unused-function -Isrc tests/test_sha256.c -o $(BUILD_DIR)/test_sha256
	$(BUILD_DIR)/test_sha256

mac: $(BUILD_DIR)
	$(CC) $(CFLAGS) -Isrc src/tanabata_draw_mac.c -o $(BUILD_DIR)/tanabata-draw-mac

commitment-tool: $(BUILD_DIR)
	$(CC) $(CFLAGS) -Isrc src/commitment_tool.c -o $(BUILD_DIR)/commitment-tool

clean:
	rm -rf $(BUILD_DIR)
