CC ?= cc
PKG_CONFIG ?= pkg-config

CPPFLAGS ?=
CPPFLAGS += -Iinclude
CFLAGS ?= -O2
CFLAGS += -std=c99 -Wall -Wextra -Wpedantic -Wconversion -Wshadow \
	-Wstrict-prototypes -Wmissing-prototypes
LDFLAGS ?=
LDLIBS ?=

BUILD_DIR := build
OBJ_DIR := $(BUILD_DIR)/obj
BEAR_CONFIG := $(BUILD_DIR)/bear.yaml
CC_PATH := $(shell command -v $(CC))

CORE_SOURCES := $(wildcard core/*.c)
SDL_SOURCES := $(wildcard hosts/sdl/*.c)
ASSEMBLER_SOURCES := $(wildcard assembler/*.c)
TEST_SOURCES := $(wildcard hosts/test/*.c tests/*.c)

CORE_OBJECTS := $(CORE_SOURCES:%.c=$(OBJ_DIR)/%.o)
SDL_OBJECTS := $(SDL_SOURCES:%.c=$(OBJ_DIR)/%.o)
ASSEMBLER_OBJECTS := $(ASSEMBLER_SOURCES:%.c=$(OBJ_DIR)/%.o)
TEST_OBJECTS := $(TEST_SOURCES:%.c=$(OBJ_DIR)/%.o)
OBJECTS := $(CORE_OBJECTS) $(SDL_OBJECTS) $(ASSEMBLER_OBJECTS) $(TEST_OBJECTS)
DEPENDENCIES := $(OBJECTS:.o=.d)

SDL_CFLAGS = $(shell $(PKG_CONFIG) --cflags sdl2)
SDL_LIBS = $(shell $(PKG_CONFIG) --libs sdl2)
SDL_RPATH = -Wl,-rpath,$(shell $(PKG_CONFIG) --variable=libdir sdl2)

.PHONY: all core test compdb clean
.SILENT:

all: $(BUILD_DIR)/minivm $(BUILD_DIR)/miniasm

core: $(CORE_OBJECTS)

test: $(BUILD_DIR)/test_minivm $(BUILD_DIR)/miniasm
	@$(BUILD_DIR)/test_minivm

compdb:
	@mkdir -p $(BUILD_DIR)
	@printf '%s\n' 'schema: "4.0"' 'compilers:' \
		'  - path: $(CC_PATH)' '    as: gcc' > $(BEAR_CONFIG)
	bear --config $(BEAR_CONFIG) -- $(MAKE) --no-print-directory -B all

$(BUILD_DIR)/minivm: $(CORE_OBJECTS) $(SDL_OBJECTS)
	@mkdir -p $(@D)
	$(CC) $(LDFLAGS) $^ $(SDL_LIBS) $(SDL_RPATH) $(LDLIBS) -o $@

$(BUILD_DIR)/miniasm: $(ASSEMBLER_OBJECTS)
	@mkdir -p $(@D)
	$(CC) $(LDFLAGS) $^ $(LDLIBS) -o $@

$(BUILD_DIR)/test_minivm: $(CORE_OBJECTS) $(TEST_OBJECTS)
	@mkdir -p $(@D)
	$(CC) $(LDFLAGS) $^ $(LDLIBS) -o $@

$(OBJ_DIR)/hosts/sdl/%.o: hosts/sdl/%.c
	@mkdir -p $(@D)
	$(CC) $(CPPFLAGS) $(SDL_CFLAGS) $(CFLAGS) -MMD -MP -c $< -o $@

$(OBJ_DIR)/%.o: %.c
	@mkdir -p $(@D)
	$(CC) $(CPPFLAGS) $(CFLAGS) -MMD -MP -c $< -o $@

clean:
	rm -rf $(BUILD_DIR)

-include $(DEPENDENCIES)
