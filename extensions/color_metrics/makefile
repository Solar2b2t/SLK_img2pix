# Extension overlay build for color-distance plugins.
# Does not modify the base project's source or makefile.
# Usage: make -C extensions/color_metrics -j4

EXT_DIR := $(abspath $(dir $(lastword $(MAKEFILE_LIST))))
PROJECT_ROOT := $(abspath $(EXT_DIR)/../..)
BIN_DIR := $(abspath $(PROJECT_ROOT)/../bin)
BASE_OBJ_DIR := $(PROJECT_ROOT)/build/obj
EXT_BUILD := $(EXT_DIR)/build
CC ?= gcc

SOFTLK := $(PROJECT_ROOT)/third_party/softlk
SDL3_PREFIX := $(PROJECT_ROOT)/third_party/sdl3

CPPFLAGS := -I$(PROJECT_ROOT)/include -I$(PROJECT_ROOT) -I$(EXT_DIR) -I$(SOFTLK) -I$(SOFTLK)/HLH_gui \
            -I$(SOFTLK)/3rd -I$(SOFTLK)/external -I$(SDL3_PREFIX)/include
CFLAGS := -O2 -g -std=gnu99 -fopenmp -Wall -Wextra -Wno-unused -Wno-sign-compare \
          -Wno-conversion -Wno-sign-conversion -Wno-unused-parameter -MMD -MP
SDL3_LIBDIR := $(firstword $(wildcard \
	$(SDL3_PREFIX)/lib/$(shell uname -m)-linux-gnu \
	$(SDL3_PREFIX)/lib \
	$(SDL3_PREFIX)/lib/x86_64-linux-gnu))
ifeq ($(strip $(SDL3_LIBDIR)),)
SDL3_LIBDIR := $(SDL3_PREFIX)/lib/x86_64-linux-gnu
endif
LDFLAGS := -fopenmp -L$(SDL3_LIBDIR) -Wl,-rpath-link,$(SDL3_LIBDIR) -Wl,--wrap=image64_dither
LDLIBS := -lSDL3 -lm -lpthread -ldl
SDL3_RUNTIME_DIR := $(abspath $(SDL3_LIBDIR))

EXT_SRCS := plugin_registry.c metric_oklch.c metric_cielch.c metric_cmc.c \
            metric_cam16ucs.c shared_lab.c extension_engine.c shim.c
EXT_OBJS := $(patsubst %.c,$(EXT_BUILD)/%.o,$(EXT_SRCS))

# Base objects are reused verbatim; the extension links a separate binary.
# Recursive (not immediate) so a fresh build sees objects produced by `base`.
BASE_COMMON = $(shell find $(BASE_OBJ_DIR) -name '*.o' ! -path '*/src/gui/main.o' ! -path '*/src/cli/main_cmd.o' 2>/dev/null)

.PHONY: all base clean test

all: base $(BIN_DIR)/SLK_img2pix_ext $(BIN_DIR)/SLK_img2pix_cmd_ext

base:
	$(MAKE) -C $(PROJECT_ROOT) -j4

$(EXT_BUILD)/%.o: $(EXT_DIR)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BIN_DIR)/SLK_img2pix_ext: base $(EXT_OBJS)
	@mkdir -p $(BIN_DIR)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $(BASE_COMMON) $(PROJECT_ROOT)/build/obj/src/gui/main.o $(EXT_OBJS) $(LDLIBS)

$(BIN_DIR)/SLK_img2pix_cmd_ext: base $(EXT_OBJS)
	@mkdir -p $(BIN_DIR)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $(BASE_COMMON) $(PROJECT_ROOT)/build/obj/src/cli/main_cmd.o $(EXT_OBJS) $(LDLIBS)

test: $(EXT_BUILD)/test_metrics
	LD_LIBRARY_PATH="$(SDL3_RUNTIME_DIR)$${LD_LIBRARY_PATH:+:$$LD_LIBRARY_PATH}" \
		$(EXT_BUILD)/test_metrics

$(EXT_BUILD)/test_metrics: $(EXT_DIR)/tests/test_metrics.c $(EXT_OBJS) \
                           $(PROJECT_ROOT)/src/core/oklab.c $(PROJECT_ROOT)/tests/test_support.c \
                           $(PROJECT_ROOT)/src/core/dither.c $(PROJECT_ROOT)/src/core/dither_adaptive.c \
                           $(SOFTLK)/shared/color.c
	@mkdir -p $(EXT_BUILD)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $(EXT_DIR)/tests/test_metrics.c \
		plugin_registry.c metric_oklch.c metric_cielch.c metric_cmc.c metric_cam16ucs.c \
		shared_lab.c extension_engine.c \
		$(PROJECT_ROOT)/src/core/oklab.c $(PROJECT_ROOT)/tests/test_support.c \
		$(PROJECT_ROOT)/src/core/dither.c $(PROJECT_ROOT)/src/core/dither_adaptive.c $(SOFTLK)/shared/color.c \
		$(LDLIBS)

clean:
	rm -rf $(EXT_BUILD)
	rm -f $(BIN_DIR)/SLK_img2pix_ext $(BIN_DIR)/SLK_img2pix_cmd_ext

-include $(EXT_OBJS:.o=.d)
