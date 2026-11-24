# EcoRTOS Makefile - builds the app against FreeRTOS kernel + POSIX port
FREERTOS_DIR ?= $(HOME)/wsn-energy/FreeRTOS/FreeRTOS/Source
PORT_DIR      = $(FREERTOS_DIR)/portable/ThirdParty/GCC/Posix
BUILD         = build
TARGET        = $(BUILD)/ecortos

KERNEL_SRC = $(FREERTOS_DIR)/tasks.c \
             $(FREERTOS_DIR)/queue.c \
             $(FREERTOS_DIR)/list.c \
             $(FREERTOS_DIR)/portable/MemMang/heap_3.c \
             $(PORT_DIR)/port.c \
             $(PORT_DIR)/utils/wait_for_event.c

APP_SRC = $(wildcard src/*.c)

INCLUDES = -Iinclude -I$(FREERTOS_DIR)/include -I$(PORT_DIR) -I$(PORT_DIR)/utils
CFLAGS   = -std=gnu11 -Wall -Wextra -O1 -ggdb3 $(INCLUDES) -DprojCOVERAGE_TEST=0 -MMD -MP
LDFLAGS  = -pthread

OBJS = $(patsubst %.c,$(BUILD)/%.o,$(notdir $(APP_SRC) $(KERNEL_SRC)))

vpath %.c src $(FREERTOS_DIR) $(FREERTOS_DIR)/portable/MemMang $(PORT_DIR) $(PORT_DIR)/utils

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(OBJS) $(LDFLAGS) -o $@

$(BUILD)/%.o: %.c | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD):
	mkdir -p $(BUILD)

run: all
	./$(TARGET)

clean:
	rm -rf $(BUILD)

# Rebuild a source file when any header it includes changes
-include $(OBJS:.o=.d)

.PHONY: all run clean
