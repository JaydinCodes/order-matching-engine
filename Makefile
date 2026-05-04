CXX := g++
BASE_CXXFLAGS := -std=c++20 -Wall -Wextra -pedantic
CXXFLAGS := $(BASE_CXXFLAGS) -O2
PERF_CXXFLAGS := $(BASE_CXXFLAGS) -O3 -g -fno-omit-frame-pointer
INCLUDES := -Isrc
BUILD_DIR := build
EXEEXT :=

ifeq ($(OS),Windows_NT)
EXEEXT := .exe
endif

APP := $(BUILD_DIR)/order_matching_engine$(EXEEXT)
ENGINE_TESTS := $(BUILD_DIR)/engine_tests$(EXEEXT)
BENCH := bench_run$(EXEEXT)
EXCHANGE := exchange$(EXEEXT)
DETERMINISTIC_TESTS := engine_deterministic_tests$(EXEEXT)

MVP_HEADERS := src/domain.hpp src/order_book.hpp src/matching_engine.hpp src/engine.hpp
PERF_HEADERS := src/engine_pool.hpp src/engine_array.hpp

PERF_MODE ?= maintenance
PERF_OPS ?= 5000000
PERF_SEED ?= 12345

.PHONY: all app bench exchange perf-build perf perf-quick perf-check run_maint run_match test test-mvp test-deterministic clean

all: app bench test

$(BUILD_DIR):
	mkdir $(BUILD_DIR)

app: $(APP)

$(APP): main.cpp $(MVP_HEADERS) | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(INCLUDES) main.cpp -o $(APP)

bench: $(BENCH)

$(BENCH): bench/bench.cpp src/engine_pool.hpp
	$(CXX) $(CXXFLAGS) $(INCLUDES) bench/bench.cpp -o $(BENCH)

exchange: $(EXCHANGE)

$(EXCHANGE): bench/bench.cpp src/engine_pool.hpp
	$(CXX) $(CXXFLAGS) $(INCLUDES) bench/bench.cpp -o $(EXCHANGE)

perf-build: bench/bench.cpp src/engine_pool.hpp
	$(CXX) $(PERF_CXXFLAGS) $(INCLUDES) bench/bench.cpp -o $(EXCHANGE)

# Profiling notes:
# - Use `--` after `perf record` so exchange flags (--mode/--ops/--seed) are never parsed as perf flags.
# - Use software event `cpu-clock` because Codespaces commonly restricts hardware counters.
perf: perf-build
	PERF_MODE=$(PERF_MODE) PERF_OPS=$(PERF_OPS) PERF_SEED=$(PERF_SEED) ./scripts/perf_workflow.sh run

perf-quick: perf-build
	PERF_MODE=$(PERF_MODE) PERF_OPS=200000 PERF_SEED=$(PERF_SEED) ./scripts/perf_workflow.sh quick

perf-check: exchange
	./scripts/perf_workflow.sh check

run_maint: bench
	./$(BENCH) --mode maintenance --ops 5000000 --seed 12345

run_match: bench
	./$(BENCH) --mode match --ops 5000000 --seed 12345 --cross 90

test: test-mvp test-deterministic

test-mvp: $(ENGINE_TESTS)
	$(ENGINE_TESTS)

$(ENGINE_TESTS): tests/test_engine.cpp $(MVP_HEADERS) | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(INCLUDES) tests/test_engine.cpp -o $(ENGINE_TESTS)

test-deterministic: $(DETERMINISTIC_TESTS)
	./$(DETERMINISTIC_TESTS)

$(DETERMINISTIC_TESTS): tests/engine_deterministic_tests.cpp src/engine_pool.hpp
	$(CXX) $(CXXFLAGS) $(INCLUDES) tests/engine_deterministic_tests.cpp -o $(DETERMINISTIC_TESTS)

clean:
	rm -rf $(BUILD_DIR)
	rm -f bench_run bench_run.exe exchange exchange.exe exhange exhange.exe engine_deterministic_tests engine_deterministic_tests.exe main main.exe perf.data perf.data.old perf_report.txt perf.script src/perf.data
