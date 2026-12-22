CXX = c++
PYTHON = python3
PLOT_PYTHON = $(PYTHON)
CPPFLAGS += -Ilib
CXXFLAGS = -std=c++20 -Wall -Wextra -Wpedantic -g
RELEASE_FLAGS = $(CXXFLAGS) -O3 -DNDEBUG
SANITIZERS = address,undefined
SANITIZER_FLAGS = -O1 -fsanitize=$(SANITIZERS) -fno-sanitize-recover=all -fno-omit-frame-pointer

HEADERS = $(wildcard lib/*/*.h lib/*/*.hpp lib/*/*.tpp lib/*/impl/*.tpp src/*/*.h tests/*.h tests/*.tpp)
APP_SOURCES = $(wildcard src/console/*.cpp)
TEST_SOURCES = $(wildcard tests/*.cpp)
BENCH_SOURCES = src/benchmark/Benchmark.cpp
BENCH_SIZES = 10000 50000 100000 500000 1000000 5000000 10000000 100000000
RESULTS = results/timings.csv
PLOT = results/timings.png

.PHONY: all run test sanitize bench bench-quick plot clean

all: build/tree build/tests build/benchmark

build:
	mkdir -p build

build/tree: $(APP_SOURCES) $(HEADERS) Makefile | build
	$(CXX) $(CPPFLAGS) $(RELEASE_FLAGS) $(APP_SOURCES) -o $@

build/tests: $(TEST_SOURCES) $(HEADERS) Makefile | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -O1 $(TEST_SOURCES) -o $@

build/benchmark: $(BENCH_SOURCES) $(HEADERS) Makefile | build
	$(CXX) $(CPPFLAGS) $(RELEASE_FLAGS) -DBENCHMARK_FLAGS='"$(RELEASE_FLAGS)"' $(BENCH_SOURCES) -o $@

build/tree-$(SANITIZERS): $(APP_SOURCES) $(HEADERS) Makefile | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(SANITIZER_FLAGS) $(APP_SOURCES) -o $@

build/tests-$(SANITIZERS): $(TEST_SOURCES) $(HEADERS) Makefile | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(SANITIZER_FLAGS) $(TEST_SOURCES) -o $@

run: build/tree
	./build/tree

test: build/tree build/tests
	./build/tests
	$(PYTHON) tests/ConsoleTests.py ./build/tree

sanitize: build/tree-$(SANITIZERS) build/tests-$(SANITIZERS)
	$(PYTHON) -c 'import subprocess, sys; subprocess.run(sys.argv[1:], check=True, timeout=30)' ./build/tests-$(SANITIZERS)
	$(PYTHON) tests/ConsoleTests.py ./build/tree-$(SANITIZERS)

bench: build/benchmark
	$(PLOT_PYTHON) -c 'import matplotlib'
	mkdir -p results
	./build/benchmark $(RESULTS) $(BENCH_SIZES)
	$(PLOT_PYTHON) scripts/plot.py $(RESULTS) $(PLOT)

bench-quick: build/benchmark
	./build/benchmark build/timings-quick.csv 10000 50000 100000

plot:
	$(PLOT_PYTHON) scripts/plot.py $(RESULTS) $(PLOT)

clean:
	rm -rf build
