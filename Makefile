CXX ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -Wpedantic -Iinclude

TARGET := jrms
TEST_TARGET := test_jrms

HEADERS := include/Array.hpp include/LinkedList.hpp include/Matching.hpp
CORE_SRCS := src/Array.cpp src/LinkedList.cpp src/Matching.cpp
SRCS := $(CORE_SRCS) src/main.cpp
TEST_SRCS := $(CORE_SRCS) tests/test_jrms.cpp

BENCH_DIR := data/bench
BENCH_JOBS ?= 1000
BENCH_RESUMES ?= 1000
BENCH_SEED ?= 42

.PHONY: all test bench run verify clean

all: $(TARGET)

$(TARGET): $(SRCS) $(HEADERS)
	$(CXX) $(CXXFLAGS) $(SRCS) -o $(TARGET)

$(TEST_TARGET): $(TEST_SRCS) $(HEADERS)
	$(CXX) $(CXXFLAGS) $(TEST_SRCS) -o $(TEST_TARGET)

test: $(TEST_TARGET)
	./$(TEST_TARGET)

bench: $(TARGET)
	python3 scripts/generate_dataset.py --seed $(BENCH_SEED) --jobs $(BENCH_JOBS) --resumes $(BENCH_RESUMES) --out-dir $(BENCH_DIR)
	./$(TARGET) --jobs $(BENCH_DIR)/jobs.csv --resumes $(BENCH_DIR)/resumes.csv --bench-only --json-bench bench_results.json
	cat bench_results.json

run: $(TARGET)
	./$(TARGET) --jobs data/sample_jobs.csv --resumes data/sample_resumes.csv --out top10_per_job.csv --top 5 --json-bench sample_bench.json

verify:
	python3 scripts/verify_output.py top10_per_job.csv --expected-top 5

clean:
	rm -rf $(TARGET) $(TEST_TARGET) top10_per_job.csv bench_results.json sample_bench.json $(BENCH_DIR)
