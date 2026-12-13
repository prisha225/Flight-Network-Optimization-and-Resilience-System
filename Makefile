# Requires GNU make.  (Windows: use WSL/MSYS2, or use CMake instead.)
.RECIPEPREFIX = >
CXX      ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -Iinclude
LIB      := src/routing.cpp src/flow.cpp src/airport_flow.cpp src/resilience.cpp src/generator.cpp src/loader.cpp
BUILD    := build
TESTS    := $(BUILD)/test_routing $(BUILD)/test_flow $(BUILD)/test_resilience

all: $(BUILD)/flightnet $(BUILD)/stress_test

$(BUILD):
> mkdir -p $(BUILD)

$(BUILD)/flightnet: src/main.cpp $(LIB) | $(BUILD)
> $(CXX) $(CXXFLAGS) $^ -o $@

$(BUILD)/stress_test: bench/stress_test.cpp $(LIB) | $(BUILD)
> $(CXX) $(CXXFLAGS) $^ -o $@

$(BUILD)/test_%: tests/test_%.cpp $(LIB) | $(BUILD)
> $(CXX) $(CXXFLAGS) -Itests $^ -o $@

test: $(TESTS)
> @for t in $(TESTS); do ./$$t || exit 1; done

bench: $(BUILD)/stress_test
> ./$(BUILD)/stress_test --networks 10000 --out results.csv

clean:
> rm -rf $(BUILD)

.PHONY: all test bench clean
