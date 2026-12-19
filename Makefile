CXX = g++
CPPFLAGS = -Iinclude
CXXFLAGS = -std=c++17 -Wall -Wextra -O2

BUILD_DIR = build

NODE_OBJ = $(BUILD_DIR)/HuffmanNode.o
HEAP_OBJ = $(BUILD_DIR)/MinHeap.o

TEST_BINS = test_heap

.PHONY: all test bench clean

all: $(NODE_OBJ) $(HEAP_OBJ)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(BUILD_DIR)/HuffmanNode.o: src/HuffmanNode.cpp include/HuffmanNode.h | $(BUILD_DIR)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@

$(BUILD_DIR)/MinHeap.o: src/MinHeap.cpp include/MinHeap.h include/HuffmanNode.h | $(BUILD_DIR)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@

test_heap: tests/test_heap.cpp $(NODE_OBJ) $(HEAP_OBJ)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< $(NODE_OBJ) $(HEAP_OBJ) -o $@

test: $(TEST_BINS)
	./test_heap

bench:
	@echo "Benchmark not built yet."

clean:
	rm -rf $(BUILD_DIR) $(TEST_BINS) huff compare_queues *.o
