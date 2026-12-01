.DEFAULT_GOAL := install-files

.PHONY: all ce install-files build target debug gfx version test basic web serve help clean clean-install

all ce: install-files
target: build

install-files: build
	$(MAKE) -f Makefile.ce stage-install-files

build debug gfx version:
	$(MAKE) -f Makefile.ce $@

test:
	$(MAKE) -f Makefile.host $@

basic:
	python3 scripts/build_basic.py

web:
	mkdir -p dist/web
	emcc -std=c11 -O2 -Wall -Wextra -Werror -D_POSIX_C_SOURCE=200809L \
		-Isrc/core \
		src/core/grid.c \
		src/core/minheap.c \
		src/core/pathfind.c \
		src/core/maze.c \
		src/web/web_api.c \
		-s MODULARIZE=1 \
		-s EXPORT_NAME=createPathfindModule \
		-s EXPORTED_FUNCTIONS='["_web_init","_web_grid_width","_web_grid_height","_web_get_grid_stride","_web_set_grid_size","_web_get_cells_ptr","_web_get_start_x","_web_get_start_y","_web_get_goal_x","_web_get_goal_y","_web_toggle_wall","_web_set_wall","_web_set_start","_web_set_goal","_web_clear_search","_web_clear_walls","_web_generate_maze","_web_search_init","_web_search_step","_web_search_solve","_web_get_status","_web_get_nodes_expanded","_web_get_peak_open_set","_web_get_path_length","_web_get_execution_time_us","_web_get_path_found"]' \
		-s EXPORTED_RUNTIME_METHODS='["HEAPU8"]' \
		-s ENVIRONMENT=web \
		-o dist/web/pathfind.js
	cp web/index.html web/style.css web/app.js dist/web/

serve: web
	@echo "Serving at http://localhost:8000 (Ctrl+C to stop)"
	@(sleep 1 && (open http://localhost:8000 2>/dev/null || xdg-open http://localhost:8000 2>/dev/null || true)) &
	@python3 -m http.server 8000 --directory dist/web

help:
	@printf '%s\n' \
	    'make, make ce, make install-files  Build and package the calculator program' \
	    'make build                         Build bin/PATHFIND.8xp' \
	    'make test                          Run native C tests' \
	    'make basic                         Package the standalone TI-BASIC program' \
	    'make web                           Build dist/web WebAssembly sandbox (requires emcc)' \
	    'make serve                         Build and open the local web sandbox in a browser' \
	    'make clean                         Remove bin/, obj/, and dist/' \
	    'make help                          List common commands'

clean: clean-install
	rm -rf bin obj

clean-install:
	rm -rf dist
