CXX = c++
PYTHON = python3
PLOT_PYTHON = $(PYTHON)
WX_CONFIG ?= wx-config
CXXFLAGS = -std=c++20 -Wall -Wextra -Wpedantic -g
RELEASE_FLAGS = $(CXXFLAGS) -O2 -DNDEBUG
SANITIZER_FLAGS = $(CXXFLAGS) -O1 -fno-sanitize-recover=all -fno-omit-frame-pointer

ifeq ($(shell uname -s),Darwin)
ASAN_BREW_CXX := $(firstword $(wildcard /opt/homebrew/opt/llvm@22/bin/clang++ /usr/local/opt/llvm@22/bin/clang++))
endif
ifeq ($(origin CXX),command line)
ASAN_CXX ?= $(CXX)
endif
ASAN_CXX ?= $(or $(ASAN_BREW_CXX),$(CXX))

HEADER_FILES = $(wildcard lib/*/*.h src/*/*.h tests/*.h)
SHARED_HEADERS = $(wildcard ../lr1/lib/*.h ../lr1/lib/tree/*.h ../lr1/lib/tree/impl/*.tpp \
    ../lr1/lib/containers/*.h ../lr1/lib/containers/*.tpp ../lr1/lib/interfaces/*.h)
HEADERS = $(HEADER_FILES) $(wildcard lib/*/*.tpp lib/*/impl/*.tpp) $(SHARED_HEADERS)
LIB_SOURCES = src/text/Utf8.cpp src/text/TextLayout.cpp \
	lib/index/WordPageIndex.cpp lib/library/Book.cpp lib/library/Library.cpp src/benchmark/Benchmark.cpp
TEST_CASES = $(filter-out tests/main.cpp,$(wildcard tests/*.cpp))
UI_SUPPORT = src/ui/UiSupport.cpp
APP_SOURCES = src/main.cpp src/ui/Ui.cpp $(UI_SUPPORT) $(LIB_SOURCES) $(TEST_CASES)
GUI_SOURCES = src/ui/Gui.cpp $(UI_SUPPORT) $(LIB_SOURCES)
TEST_SOURCES = tests/main.cpp $(LIB_SOURCES) $(TEST_CASES)
RESULTS = results/results.csv
PLOT = results/time.png

.PHONY: all run console gui test check-headers asan sanitize ubsan leaks leaks-console \
	bench benchmark bench-quick plot clean FORCE_ASAN_TOOLCHAIN

all: build/app build/tests

build:
	mkdir -p build

build/app: $(APP_SOURCES) $(HEADERS) Makefile | build
	$(CXX) $(RELEASE_FLAGS) $(APP_SOURCES) -o $@

build/tests: $(TEST_SOURCES) $(HEADERS) Makefile | build
	$(CXX) $(CXXFLAGS) -O1 $(TEST_SOURCES) -o $@

build/asan-toolchain: FORCE_ASAN_TOOLCHAIN | build
	@set -e; temp=$$(mktemp "$@.XXXXXX"); trap 'rm -f "$$temp"' EXIT; \
		{ printf '%s\n' "$(ASAN_CXX)"; $(ASAN_CXX) --version; } > "$$temp"; \
		cmp -s "$$temp" "$@" || mv -f "$$temp" "$@"

build/app-asan: $(APP_SOURCES) $(HEADERS) Makefile build/asan-toolchain | build
	$(ASAN_CXX) $(SANITIZER_FLAGS) -fsanitize=address,undefined $(APP_SOURCES) -o $@

build/tests-asan: $(TEST_SOURCES) $(HEADERS) Makefile build/asan-toolchain | build
	$(ASAN_CXX) $(SANITIZER_FLAGS) -fsanitize=address,undefined $(TEST_SOURCES) -o $@

build/app-ubsan: $(APP_SOURCES) $(HEADERS) Makefile | build
	$(CXX) $(SANITIZER_FLAGS) -fsanitize=undefined $(APP_SOURCES) -o $@

build/tests-ubsan: $(TEST_SOURCES) $(HEADERS) Makefile | build
	$(CXX) $(SANITIZER_FLAGS) -fsanitize=undefined $(TEST_SOURCES) -o $@

run console: build/app
	./build/app console

build/gui: $(GUI_SOURCES) $(HEADERS) Makefile | build
	@command -v "$(WX_CONFIG)" >/dev/null || { echo 'Для окна нужен wxWidgets с wx-config.' >&2; exit 1; }
	$(CXX) $(RELEASE_FLAGS) $$("$(WX_CONFIG)" --cxxflags) $(GUI_SOURCES) $$("$(WX_CONFIG)" --libs core,base) -o $@

gui: build/gui
	./build/gui

check-headers:
	@set -e; for header in $(HEADER_FILES); do \
		printf '#include "%s"\n' "$$header" | $(CXX) $(CXXFLAGS) -I. -x c++ -fsyntax-only -; \
	done

test: check-headers build/tests build/app
	./build/tests
	$(PYTHON) tests/ConsoleTests.py ./build/app

asan: build/tests-asan build/app-asan
	$(PYTHON) -c 'import subprocess, sys; subprocess.run(sys.argv[1:], check=True, timeout=30)' ./build/tests-asan
	$(PYTHON) tests/ConsoleTests.py ./build/app-asan
ifneq ($(wildcard $(dir $(ASAN_CXX))llvm-symbolizer),)
asan: export ASAN_SYMBOLIZER_PATH ?= $(dir $(ASAN_CXX))llvm-symbolizer
endif

sanitize: asan

ubsan: build/tests-ubsan build/app-ubsan
	./build/tests-ubsan
	$(PYTHON) tests/ConsoleTests.py ./build/app-ubsan

leaks: build/tests
	MallocScribble=1 /usr/bin/leaks --noContent --atExit -- ./build/tests

leaks-console: build/app
	MallocScribble=1 /usr/bin/leaks --noContent --atExit -- ./build/app console

bench benchmark: build/app
	./build/app benchmark full "$(RESULTS)"

bench-quick: build/app
	./build/app benchmark quick build/results-quick.csv

plot:
	$(PLOT_PYTHON) scripts/plot.py "$(RESULTS)" "$(PLOT)"

clean:
	rm -rf build
