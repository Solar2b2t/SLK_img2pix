# Local iterative build configuration for SLK_img2pixel.
#
# Layout expected by this Makefile:
#   <project>/                 source files
#   <project>/third_party/softlk   vendored SoftLK dependencies (HLH, HLH_gui, shared, external, 3rd)
#   <project>/third_party/sdl3     vendored SDL3 headers and shared library
#   <project>/../bin               output binaries (default)
#
# Typical workflow:
#   make -j4          # incremental build, writes ../bin/SLK_img2pix and ../bin/SLK_img2pix_cmd
#   LD_LIBRARY_PATH="$HOME/Downloads/slk-img2pixel-win64 (Copy)/softlk-tools/deps/usr/lib/x86_64-linux-gnu" ../bin/SLK_img2pix
#
# No rebuild happens on the launch command: the binary is executed directly.
# `make run` is provided as a convenience wrapper that rebuilds only when
# sources actually change.

CC ?= gcc
PROJECT_ROOT := $(CURDIR)
SOFTLK_ROOT ?= third_party/softlk
SDL3_PREFIX ?= third_party/sdl3
BUILD_DIR ?= build
BIN_DIR ?= $(abspath $(PROJECT_ROOT)/../bin)

# Include paths: project headers plus the vendored SoftLK and SDL3 trees.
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

SDL3_LIBDIR ?= $(SDL3_PREFIX)/lib/x86_64-linux-gnu
LDFLAGS += -fopenmp -L$(SDL3_LIBDIR) -Wl,-rpath-link,$(SDL3_LIBDIR)
LDLIBS += -lSDL3 -lm -lpthread -ldl

PROJECT_SRCS := $(wildcard *.c)
SHARED_SRCS  := $(wildcard $(SOFTLK_ROOT)/shared/*.c)
LUA_SRCS     := $(wildcard $(SOFTLK_ROOT)/external/lua/*.c)
SOFTLK_SRCS  := $(SOFTLK_ROOT)/HLH_gui/HLH_gui_all.c \
                $(SOFTLK_ROOT)/HLH/HLH_base_all.c

COMMON_SRCS := $(PROJECT_SRCS) $(SHARED_SRCS) $(LUA_SRCS) $(SOFTLK_SRCS)
GUI_SRCS := $(COMMON_SRCS) main/main.c
CMD_SRCS := $(COMMON_SRCS) main/main_cmd.c

GUI_OBJS := $(patsubst %.c,$(BUILD_DIR)/obj/%.o,$(GUI_SRCS))
CMD_OBJS := $(patsubst %.c,$(BUILD_DIR)/obj/%.o,$(CMD_SRCS))

.PHONY: all clean run run-cmd test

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

# The user-facing command uses LD_LIBRARY_PATH directly. The default here
# points at the exact dependency bundle used during local testing; override
# SLK_SDL3_LIBDIR for a clean packaged binary.
SLK_SDL3_LIBDIR ?= $(HOME)/Downloads/slk-img2pixel-win64 (Copy)/softlk-tools/deps/usr/lib/x86_64-linux-gnu

run: $(BIN_DIR)/SLK_img2pix
	LD_LIBRARY_PATH="$(SLK_SDL3_LIBDIR)$${LD_LIBRARY_PATH:+:$$LD_LIBRARY_PATH}" \
		"$(BIN_DIR)/SLK_img2pix"

run-cmd: $(BIN_DIR)/SLK_img2pix_cmd
	LD_LIBRARY_PATH="$(SLK_SDL3_LIBDIR)$${LD_LIBRARY_PATH:+:$$LD_LIBRARY_PATH}" \
		"$(BIN_DIR)/SLK_img2pix_cmd"

test:
	./tests/build.sh

clean:
	rm -rf $(BUILD_DIR)
	rm -f $(BIN_DIR)/SLK_img2pix $(BIN_DIR)/SLK_img2pix_cmd

-include $(GUI_OBJS:.o=.d) $(CMD_OBJS:.o=.d)
