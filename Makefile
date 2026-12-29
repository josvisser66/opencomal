VERSION := $(shell cat src/VERSION)
IMAGE ?= josv/opencomal:$(VERSION)

.PHONY: all top help almostclean clean tests container run run-tests win32 win64 windows test_windows build

# Keep a single dependency graph for parallel native and cross builds.
BUILD_TARGETS := all tests win32 win64 windows test_windows
$(BUILD_TARGETS): build

build:
	$(MAKE) -C src $(filter $(BUILD_TARGETS),$(subst top,all,$(MAKECMDGOALS)))

top: all

help:
	@echo "OpenComal root Makefile"
	@echo
	@echo "Targets:"
	@echo "  make              Build native binaries in bin/"
	@echo "  make win64        Cross-compile x86-64 Windows binaries in bin/win64/"
	@echo "  make win32        Cross-compile x86 Windows binaries in bin/win32/"
	@echo "  make windows      Cross-compile both Windows architectures"
	@echo "  make test_windows Check Windows executables (set WINE=wine to run them)"
	@echo "  make tests        Build and run the native regression tests"
	@echo "  make clean        Remove generated build output"
	@echo "  make almostclean  Remove intermediate build output"
	@echo "  make container    Build Docker image $(IMAGE)"
	@echo "  make run          Run the Docker image interactively"
	@echo "  make run-tests    Run tests inside the Docker image"

almostclean:
	$(MAKE) -C src almostclean

clean:
	$(MAKE) -C src clean

container:
	$(MAKE) -C src buildinfo
	docker build . -t $(IMAGE)

run: container
	docker run -it $(IMAGE)

run-tests: container
	docker run --rm $(IMAGE) /opencomal/bin/opencomal_tests /opencomal/samples/tests
