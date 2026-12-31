# Local iterative build configuration for SLK_img2pixel.
#
# Layout expected by this Makefile:
#   <project>/include          first-party headers
#   <project>/src              first-party C sources (core, gui, cli, platform)
#   <project>/third_party/softlk   vendored SoftLK dependencies (HLH, HLH_gui, shared, external, 3rd)
#   <project>/third_party/sdl3     vendored SDL3 headers and shared library
#   <project>/../bin               output binaries (default)
#
# Typical workflow:
#   make -j4          # incremental build, writes ../bin/SLK_img2pix and ../bin/SLK_img2pix_cmd
#   ./scripts/run_local.sh    # launches ../bin/SLK_img2pix using the vendored SDL3 runtime
#   make test         # builds and runs the C regression tests
#   make package      # builds a portable Linux archive under dist/
#
# No rebuild happens on the launch command: the binary is executed directly.

CC ?= gcc
PROJECT_ROOT := $(CURDIR)
SOFTLK_ROOT ?= third_party/softlk
SDL3_PREFIX ?= third_party/sdl3
BUILD_DIR ?= build
BIN_DIR ?= $(abspath $(PROJECT_ROOT)/../bin)

# Include paths: project headers plus the vendored SoftLK and SDL3 trees.
CPPFLAGS += -I$(PROJECT_ROOT)/include
CPPFLAGS += -I$(PROJECT_ROOT)
CPPFLAGS += -I$(SOFTLK_ROOT)
CPPFLAGS += -I$(SOFTLK_ROOT)/HLH_gui
CPPFLAGS += -I$(SOFTLK_ROOT)/3rd
CPPFLAGS += -I$(SOFTLK_ROOT)/external
CPPFLAGS += -I$(SDL3_PREFIX)/include

CFLAGS ?= -O2 -g
CFLAGS += -std=gnu99 -fopenmp -DLUA_USE_POSIX
CFLAGS += -Wall -Wextra -Wno-unused -Wno-sign-compare
CFLAGS += -Wno-conversion -Wno-sign-conversion -Wno-unused-parameter
CFLAGS += -MMD -MP

# Prefer the architecture-specific vendored library directory, then lib/.
SDL3_LIBDIR ?= $(firstword $(wildcard \
	$(SDL3_PREFIX)/lib/$(shell uname -m)-linux-gnu \
	$(SDL3_PREFIX)/lib \
	$(SDL3_PREFIX)/lib/x86_64-linux-gnu))
ifeq ($(strip $(SDL3_LIBDIR)),)
SDL3_LIBDIR := $(SDL3_PREFIX)/lib/x86_64-linux-gnu
endif
LDFLAGS += -fopenmp -L$(SDL3_LIBDIR) -Wl,-rpath-link,$(SDL3_LIBDIR)
LDLIBS += -lSDL3 -lm -lpthread -ldl

PROJECT_SRCS := $(wildcard src/core/*.c) $(filter-out src/gui/main.c,$(wildcard src/gui/*.c))
SHARED_SRCS  := $(wildcard $(SOFTLK_ROOT)/shared/*.c)
LUA_SRCS     := $(wildcard $(SOFTLK_ROOT)/external/lua/*.c)
SOFTLK_SRCS  := $(SOFTLK_ROOT)/HLH_gui/HLH_gui_all.c \
                $(SOFTLK_ROOT)/HLH/HLH_base_all.c

COMMON_SRCS := $(PROJECT_SRCS) $(SHARED_SRCS) $(LUA_SRCS) $(SOFTLK_SRCS)
GUI_SRCS := $(COMMON_SRCS) src/gui/main.c
CMD_SRCS := $(COMMON_SRCS) src/cli/main_cmd.c

GUI_OBJS := $(patsubst %.c,$(BUILD_DIR)/obj/%.o,$(GUI_SRCS))
CMD_OBJS := $(patsubst %.c,$(BUILD_DIR)/obj/%.o,$(CMD_SRCS))

SDL3_RUNTIME_DIR ?= $(abspath $(SDL3_LIBDIR))

.PHONY: all clean run run-cmd test ext ext-test package

all: $(BIN_DIR)/SLK_img2pix $(BIN_DIR)/SLK_img2pix_cmd

$(BUILD_DIR)/obj/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BIN_DIR)/SLK_img2pix: $(GUI_OBJS)
	@mkdir -p $(BIN_DIR)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $^ $(LDLIBS)

$(BIN_DIR)/SLK_img2pix_cmd: $(CMD_OBJS)
	@mkdir -p $(BIN_DIR)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $^ $(LDLIBS)

run: $(BIN_DIR)/SLK_img2pix
	LD_LIBRARY_PATH="$(SDL3_RUNTIME_DIR)$${LD_LIBRARY_PATH:+:$$LD_LIBRARY_PATH}" \
		"$(BIN_DIR)/SLK_img2pix"

run-cmd: $(BIN_DIR)/SLK_img2pix_cmd
	LD_LIBRARY_PATH="$(SDL3_RUNTIME_DIR)$${LD_LIBRARY_PATH:+:$$LD_LIBRARY_PATH}" \
		"$(BIN_DIR)/SLK_img2pix_cmd"

test:
	./tests/build.sh

# Optional color-distance extension overlay (GNU ld --wrap; Linux only here).
ext: all
	$(MAKE) -C extensions/color_metrics

ext-test:
	$(MAKE) -C extensions/color_metrics test

package: all
	SLK_BIN_DIR="$(BIN_DIR)" ./packaging/linux/package_portable.sh --skip-build

clean:
	rm -rf $(BUILD_DIR)
	rm -f $(BIN_DIR)/SLK_img2pix $(BIN_DIR)/SLK_img2pix_cmd

-include $(GUI_OBJS:.o=.d) $(CMD_OBJS:.o=.d)
