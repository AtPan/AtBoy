# ==========================================
# Project Configuration
# ==========================================

TARGET := atboy
TEST_TARGET := cpu_test

CC := gcc

SRC_DIR := src
INC_DIR := include
BIN_DIR := bin
OBJ_DIR := build/obj

MAIN := $(SRC_DIR)/main.c
TEST := $(SRC_DIR)/test.c

# ==========================================
# Compiler Configuration
# ==========================================

COMMON_CFLAGS := -std=c11 -Wall -Wextra -Wpedantic -Wshadow \
	-Wconversion -Wstrict-prototypes -Wformat=2

CFLAGS := $(COMMON_CFLAGS) -O2
DEBUG_CFLAGS := $(COMMON_CFLAGS) -g -O0 -fsanitize=address,undefined
TEST_CFLAGS := $(DEBUG_CFLAGS) -DATBOY_TEST

CPPFLAGS := -I$(INC_DIR)

SDL_CFLAGS := $(shell pkg-config sdl3 --cflags)
SDL_LIBS := $(shell pkg-config sdl3 --libs)

LDFLAGS :=
LDLIBS :=

# ==========================================
# Source Discovery
# ==========================================

# Locate all C source files
SOURCES := $(shell find $(SRC_DIR) -type f -name '*.c')

# Separate emulator sources from main driver
CORE_SOURCES := $(filter-out $(MAIN) $(TEST),$(SOURCES))

# Emulator sources
EMULATOR_SOURCES := $(CORE_SOURCES) $(MAIN)

# Test sources
TEST_SOURCES := $(filter-out $(SRC_DIR)/io/graphics/sdl.c,$(CORE_SOURCES)) $(TEST)

# ==========================================
# Object Files
# ==========================================

EMULATOR_OBJECTS := $(patsubst $(SRC_DIR)/%.c,$(OBJ_DIR)/emulator/%.o,$(EMULATOR_SOURCES))

TEST_OBJECTS := $(patsubst $(SRC_DIR)/%.c,$(OBJ_DIR)/test/%.o,$(TEST_SOURCES))

EMULATOR_DEPS := $(EMULATOR_OBJECTS:.o=.d)
TEST_DEPS := $(TEST_OBJECTS:.o=.d)

# ==========================================
# Build Targets
# ==========================================

.PHONY: all clean rebuild run debug test-cpu

all: $(BIN_DIR)/$(TARGET)

# Emulator executable
$(BIN_DIR)/$(TARGET): $(EMULATOR_OBJECTS)
	@mkdir -p $(BIN_DIR)
	$(CC) $(LDFLAGS) $^ $(SDL_LIBS) -o $@
	@echo "Build complete: $@"

# CPU test executable
$(BIN_DIR)/$(TEST_TARGET): CFLAGS := $(TEST_CFLAGS)
$(BIN_DIR)/$(TEST_TARGET): $(TEST_OBJECTS)
	@mkdir -p $(BIN_DIR)
	$(CC) $(TEST_CFLAGS) $(LDFLAGS) $^ $(LDLIBS) -o $@
	@echo "CPU test build complete: $@"

# Compile emulator sources
$(OBJ_DIR)/emulator/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(SDL_CFLAGS) -MMD -MP -c $< -o $@

# Compile test sources
$(OBJ_DIR)/test/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) -MMD -MP -c $< -o $@

# ==========================================
# Debug Target
# ==========================================

debug:
	$(MAKE) CFLAGS="$(DEBUG_CFLAGS)" all

# ==========================================
# Test Targets
# ==========================================

test-cpu: CFLAGS := $(TEST_CFLAGS)
test-cpu: $(BIN_DIR)/$(TEST_TARGET)
	./$(BIN_DIR)/$(TEST_TARGET)

# ==========================================
# Utility Targets
# ==========================================

run: all
	./$(BIN_DIR)/$(TARGET)

clean:
	rm -rf build $(BIN_DIR)

rebuild: clean all

# ==========================================
# Header Dependencies
# ==========================================

-include $(EMULATOR_DEPS)
-include $(TEST_DEPS)
