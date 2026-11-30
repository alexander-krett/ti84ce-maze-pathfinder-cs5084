.DEFAULT_GOAL := install-files

.PHONY: all ce install-files build target debug gfx version test sim basic test-basic test-ce help clean clean-install

all ce: install-files
target: build

install-files: build
	$(MAKE) -f Makefile.ce stage-install-files

build debug gfx version:
	$(MAKE) -f Makefile.ce $@

test sim:
	$(MAKE) -f Makefile.host $@

basic:
	python3 scripts/build_basic.py

test-basic:
	python3 scripts/test_basic.py

test-ce: build
	python3 scripts/cemu.py test scripts/pathfind-ce.json

help:
	@printf '%s\n' \
	    'make, make ce, make install-files  Build and package the calculator program' \
	    'make build                         Build bin/PATHFIND.8xp' \
	    'make test                          Run native C tests' \
	    'make test-ce                       Run the standalone C program in CEmu' \
	    'make sim                           Launch the terminal simulator' \
	    'make basic                         Package the standalone TI-BASIC program' \
	    'make test-basic                    Run TI-BASIC fixtures in stock OS CEmu' \
	    'make clean                         Remove bin/, obj/, and dist/' \
	    'make help                          List common commands'

clean: clean-install
	rm -rf bin obj

clean-install:
	rm -rf dist
