CXX      := g++
CXXFLAGS := -std=c++20 -O2 -Wall -Wextra -pedantic
INCLUDES := -Isrc
BUILD_DIR := build
EXEEXT :=

ifeq ($(OS),Windows_NT)
EXEEXT := .exe
endif

APP := $(BUILD_DIR)/order_matching_engine$(EXEEXT)
TESTS := $(BUILD_DIR)/engine_tests$(EXEEXT)
BENCH := $(BUILD_DIR)/bench_run$(EXEEXT)

HEADERS := src/domain.hpp src/order_book.hpp src/matching_engine.hpp src/engine.hpp

.PHONY: all app test bench clean

all: app test

$(BUILD_DIR):
	mkdir $(BUILD_DIR)

app: $(APP)

$(APP): main.cpp $(HEADERS) | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(INCLUDES) main.cpp -o $(APP)

test: $(TESTS)
	$(TESTS)

$(TESTS): tests/test_engine.cpp $(HEADERS) | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(INCLUDES) tests/test_engine.cpp -o $(TESTS)

bench: $(BENCH)

$(BENCH): bench/bench.cpp $(HEADERS) | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(INCLUDES) bench/bench.cpp -o $(BENCH)

clean:
	rm -rf $(BUILD_DIR)
