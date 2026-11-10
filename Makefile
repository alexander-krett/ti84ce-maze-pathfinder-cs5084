# ----------------------------
# Makefile Options for TI-84 Plus CE (CE C Toolchain)
# ----------------------------

NAME = PATHFIND
DESCRIPTION = "Pathfinding & Maze Sandbox"
COMPRESSED = YES
ARCHIVED = NO

CFLAGS = -Wall -Wextra -Oz -D__TARGET_84PCE__ -Isrc/core -Isrc/ce
CXXFLAGS = -Wall -Wextra -Oz -D__TARGET_84PCE__ -Isrc/core -Isrc/ce

SOURCES = src/ce/main.c src/ce/gfx_ce.c src/ce/input_ce.c \
          src/core/grid.c src/core/minheap.c src/core/pathfind.c src/core/maze.c

# ----------------------------

CEDEV_MAKEFILE := $(shell cedev-config --makefile 2>/dev/null)

ifneq ($(CEDEV_MAKEFILE),)
include $(CEDEV_MAKEFILE)
else
all:
	@echo "CE C Toolchain (cedev-config) not found on PATH."
	@echo "To build PATHFIND.8xp for your TI-84 Plus CE, install CEdev and add it to your PATH."
	@echo "To build and run tests natively on macOS, run: make -f Makefile.host test"
	@echo "To run the interactive desktop simulator, run: make -f Makefile.host sim"

clean:
	@echo "CEdev clean: nothing to clean without toolchain."
endif
