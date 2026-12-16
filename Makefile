# Build and test the hash table.
#
#   make          build build/hashmap(.exe)
#   make test     build, then run the tests
#   make clean    remove build outputs
#
# On Windows with MinGW, run mingw32-make instead of make.

CC      := gcc
CFLAGS  ?= -std=c99 -Wall -Wextra -pedantic -O2 -g
LDFLAGS ?=

SRC_DIR   := src
BUILD_DIR := build

SRCS := $(wildcard $(SRC_DIR)/*.c)
OBJS := $(patsubst $(SRC_DIR)/%.c,$(BUILD_DIR)/%.o,$(SRCS))
DEPS := $(OBJS:.o=.d)

ifeq ($(OS),Windows_NT)
    SHELL  := cmd.exe
    EXE    := .exe
    TARGET := $(BUILD_DIR)/hashmap$(EXE)
    RUN    := $(subst /,\,$(TARGET))
    MKDIR   = if not exist $(BUILD_DIR) mkdir $(BUILD_DIR)
    CLEAN   = if exist $(BUILD_DIR) del /q $(BUILD_DIR)\*.o $(BUILD_DIR)\*.d $(BUILD_DIR)\*$(EXE) 2>nul
else
    EXE    :=
    TARGET := $(BUILD_DIR)/hashmap
    RUN    := ./$(TARGET)
    MKDIR   = mkdir -p $(BUILD_DIR)
    CLEAN   = rm -f $(BUILD_DIR)/*.o $(BUILD_DIR)/*.d $(TARGET)
endif

.PHONY: all test clean

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(LDFLAGS) $^ -o $@

# -MMD -MP: generate header dependencies so editing a .h rebuilds what uses it
$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

$(BUILD_DIR):
	$(MKDIR)

test: $(TARGET)
	$(RUN)

clean:
	-$(CLEAN)

-include $(DEPS)
