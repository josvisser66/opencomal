VERSION := $(shell cat src/VERSION)
IMAGE ?= josv/opencomal:$(VERSION)

.PHONY: all top help almostclean clean tests container run run-tests

all:
	$(MAKE) -C src

top: all

help:
	@echo "OpenComal root Makefile"
	@echo
	@echo "Targets:"
	@echo "  make              Build native binaries in bin/"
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

tests:
	$(MAKE) -C src tests

container:
	$(MAKE) -C src buildinfo
	docker build . -t $(IMAGE)

run: container
	docker run -it $(IMAGE)

run-tests: container
	docker run --rm $(IMAGE) /opencomal/bin/opencomal_tests /opencomal/samples/tests
