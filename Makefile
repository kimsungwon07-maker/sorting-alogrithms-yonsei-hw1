CC ?= cc
CPPFLAGS += -I.
CFLAGS ?= -O2 -std=c11 -Wall -Wextra -Wpedantic
SOURCES = shellsort.c quicksort.c cubesort.c sortctx.c workload.c
HEADERS = sort.h sortctx.h workload.h

.PHONY: all test run sanitize clean
all: build/benchmark build/test_sort

build:
	mkdir -p build

build/benchmark: main.c $(SOURCES) $(HEADERS) | build
	$(CC) $(CPPFLAGS) $(CFLAGS) main.c $(SOURCES) -o $@

build/test_sort: tests/test_sort.c $(SOURCES) $(HEADERS) | build
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_sort.c $(SOURCES) -o $@

test: build/test_sort
	./build/test_sort

run: build/benchmark
	mkdir -p results
	./build/benchmark > results/benchmark.tmp
	mv results/benchmark.tmp results/benchmark.csv
	@echo "Saved results/benchmark.csv"

sanitize: | build
	$(CC) $(CPPFLAGS) -O1 -g -std=c11 -Wall -Wextra -Wpedantic -fsanitize=address,undefined -fno-omit-frame-pointer tests/test_sort.c $(SOURCES) -o build/test_sanitize
	./build/test_sanitize

clean:
	rm -rf build
