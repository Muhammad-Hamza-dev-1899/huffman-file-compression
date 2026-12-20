CXX = g++
CPPFLAGS = -Iinclude
CXXFLAGS = -std=c++17 -Wall -Wextra -O2
SAN_CXXFLAGS = -std=c++17 -Wall -Wextra -g -O1 -fsanitize=address,undefined

BUILD_DIR = build
SAN_DIR = build-sanitize
SAN_OBJ_DIR = $(SAN_DIR)/obj

CORE_OBJS = $(BUILD_DIR)/HuffmanNode.o $(BUILD_DIR)/MinHeap.o $(BUILD_DIR)/SortedList.o $(BUILD_DIR)/HashTable.o $(BUILD_DIR)/BitWriter.o $(BUILD_DIR)/BitReader.o $(BUILD_DIR)/HuffmanTree.o
CLI_OBJS = $(CORE_OBJS) $(BUILD_DIR)/Checksum.o $(BUILD_DIR)/Compressor.o $(BUILD_DIR)/main.o

SAN_CORE_OBJS = $(SAN_OBJ_DIR)/HuffmanNode.o $(SAN_OBJ_DIR)/MinHeap.o $(SAN_OBJ_DIR)/SortedList.o $(SAN_OBJ_DIR)/HashTable.o $(SAN_OBJ_DIR)/BitWriter.o $(SAN_OBJ_DIR)/BitReader.o $(SAN_OBJ_DIR)/HuffmanTree.o
SAN_CLI_OBJS = $(SAN_CORE_OBJS) $(SAN_OBJ_DIR)/Checksum.o $(SAN_OBJ_DIR)/Compressor.o $(SAN_OBJ_DIR)/main.o

TEST_BINS = test_heap test_list test_hash test_tree test_bits test_failures
SAN_TEST_BINS = $(SAN_DIR)/test_heap $(SAN_DIR)/test_list $(SAN_DIR)/test_hash $(SAN_DIR)/test_tree $(SAN_DIR)/test_bits $(SAN_DIR)/test_failures

.PHONY: all test sanitize bench clean

all: huff

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(SAN_OBJ_DIR):
	mkdir -p $(SAN_OBJ_DIR)

$(BUILD_DIR)/HuffmanNode.o: src/HuffmanNode.cpp include/HuffmanNode.h | $(BUILD_DIR)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@

$(BUILD_DIR)/MinHeap.o: src/MinHeap.cpp include/MinHeap.h include/HuffmanNode.h | $(BUILD_DIR)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@

$(BUILD_DIR)/SortedList.o: src/SortedList.cpp include/SortedList.h include/HuffmanNode.h | $(BUILD_DIR)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@

$(BUILD_DIR)/HashTable.o: src/HashTable.cpp include/HashTable.h | $(BUILD_DIR)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@

$(BUILD_DIR)/BitWriter.o: src/BitWriter.cpp include/BitWriter.h | $(BUILD_DIR)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@

$(BUILD_DIR)/BitReader.o: src/BitReader.cpp include/BitReader.h | $(BUILD_DIR)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@

$(BUILD_DIR)/HuffmanTree.o: src/HuffmanTree.cpp include/HuffmanTree.h include/MinHeap.h include/SortedList.h include/HashTable.h include/HuffmanNode.h include/BitWriter.h include/BitReader.h | $(BUILD_DIR)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@

$(BUILD_DIR)/Checksum.o: src/Checksum.cpp include/Checksum.h | $(BUILD_DIR)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@

$(BUILD_DIR)/Compressor.o: src/Compressor.cpp include/Compressor.h include/Checksum.h include/HuffmanTree.h include/HashTable.h include/MinHeap.h include/HuffmanNode.h include/BitWriter.h include/BitReader.h | $(BUILD_DIR)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@

$(BUILD_DIR)/main.o: src/main.cpp include/Compressor.h | $(BUILD_DIR)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@

huff: $(CLI_OBJS)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(CLI_OBJS) -o $@

test_heap: tests/test_heap.cpp $(BUILD_DIR)/HuffmanNode.o $(BUILD_DIR)/MinHeap.o
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< $(BUILD_DIR)/HuffmanNode.o $(BUILD_DIR)/MinHeap.o -o $@

test_list: tests/test_list.cpp $(CORE_OBJS)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< $(CORE_OBJS) -o $@

test_hash: tests/test_hash.cpp $(BUILD_DIR)/HashTable.o
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< $(BUILD_DIR)/HashTable.o -o $@

test_failures: tests/test_failures.cpp $(CORE_OBJS)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $^ -Wl,--wrap=_Znwm -o $@

test_tree: tests/test_tree.cpp $(CORE_OBJS)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< $(CORE_OBJS) -o $@

test_bits: tests/test_bits.cpp $(BUILD_DIR)/BitWriter.o $(BUILD_DIR)/BitReader.o $(BUILD_DIR)/Checksum.o
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< $(BUILD_DIR)/BitWriter.o $(BUILD_DIR)/BitReader.o $(BUILD_DIR)/Checksum.o -o $@

compare_queues: bench/compare_queues.cpp $(CORE_OBJS)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< $(CORE_OBJS) -o $@

$(SAN_OBJ_DIR)/HuffmanNode.o: src/HuffmanNode.cpp include/HuffmanNode.h | $(SAN_OBJ_DIR)
	$(CXX) $(CPPFLAGS) $(SAN_CXXFLAGS) -c $< -o $@

$(SAN_OBJ_DIR)/MinHeap.o: src/MinHeap.cpp include/MinHeap.h include/HuffmanNode.h | $(SAN_OBJ_DIR)
	$(CXX) $(CPPFLAGS) $(SAN_CXXFLAGS) -c $< -o $@

$(SAN_OBJ_DIR)/SortedList.o: src/SortedList.cpp include/SortedList.h include/HuffmanNode.h | $(SAN_OBJ_DIR)
	$(CXX) $(CPPFLAGS) $(SAN_CXXFLAGS) -c $< -o $@

$(SAN_OBJ_DIR)/HashTable.o: src/HashTable.cpp include/HashTable.h | $(SAN_OBJ_DIR)
	$(CXX) $(CPPFLAGS) $(SAN_CXXFLAGS) -c $< -o $@

$(SAN_OBJ_DIR)/BitWriter.o: src/BitWriter.cpp include/BitWriter.h | $(SAN_OBJ_DIR)
	$(CXX) $(CPPFLAGS) $(SAN_CXXFLAGS) -c $< -o $@

$(SAN_OBJ_DIR)/BitReader.o: src/BitReader.cpp include/BitReader.h | $(SAN_OBJ_DIR)
	$(CXX) $(CPPFLAGS) $(SAN_CXXFLAGS) -c $< -o $@

$(SAN_OBJ_DIR)/HuffmanTree.o: src/HuffmanTree.cpp include/HuffmanTree.h include/MinHeap.h include/SortedList.h include/HashTable.h include/HuffmanNode.h include/BitWriter.h include/BitReader.h | $(SAN_OBJ_DIR)
	$(CXX) $(CPPFLAGS) $(SAN_CXXFLAGS) -c $< -o $@

$(SAN_OBJ_DIR)/Checksum.o: src/Checksum.cpp include/Checksum.h | $(SAN_OBJ_DIR)
	$(CXX) $(CPPFLAGS) $(SAN_CXXFLAGS) -c $< -o $@

$(SAN_OBJ_DIR)/Compressor.o: src/Compressor.cpp include/Compressor.h include/Checksum.h include/HuffmanTree.h include/HashTable.h include/MinHeap.h include/HuffmanNode.h include/BitWriter.h include/BitReader.h | $(SAN_OBJ_DIR)
	$(CXX) $(CPPFLAGS) $(SAN_CXXFLAGS) -c $< -o $@

$(SAN_OBJ_DIR)/main.o: src/main.cpp include/Compressor.h | $(SAN_OBJ_DIR)
	$(CXX) $(CPPFLAGS) $(SAN_CXXFLAGS) -c $< -o $@

$(SAN_DIR)/huff: $(SAN_CLI_OBJS)
	$(CXX) $(CPPFLAGS) $(SAN_CXXFLAGS) $(SAN_CLI_OBJS) -o $@

$(SAN_DIR)/test_heap: tests/test_heap.cpp $(SAN_OBJ_DIR)/HuffmanNode.o $(SAN_OBJ_DIR)/MinHeap.o
	$(CXX) $(CPPFLAGS) $(SAN_CXXFLAGS) $< $(SAN_OBJ_DIR)/HuffmanNode.o $(SAN_OBJ_DIR)/MinHeap.o -o $@

$(SAN_DIR)/test_list: tests/test_list.cpp $(SAN_CORE_OBJS)
	$(CXX) $(CPPFLAGS) $(SAN_CXXFLAGS) $< $(SAN_CORE_OBJS) -o $@

$(SAN_DIR)/test_hash: tests/test_hash.cpp $(SAN_OBJ_DIR)/HashTable.o
	$(CXX) $(CPPFLAGS) $(SAN_CXXFLAGS) $< $(SAN_OBJ_DIR)/HashTable.o -o $@

$(SAN_DIR)/test_failures: tests/test_failures.cpp $(SAN_CORE_OBJS)
	$(CXX) $(CPPFLAGS) $(SAN_CXXFLAGS) $^ -Wl,--wrap=_Znwm -o $@

$(SAN_DIR)/test_tree: tests/test_tree.cpp $(SAN_CORE_OBJS)
	$(CXX) $(CPPFLAGS) $(SAN_CXXFLAGS) $< $(SAN_CORE_OBJS) -o $@

$(SAN_DIR)/test_bits: tests/test_bits.cpp $(SAN_OBJ_DIR)/BitWriter.o $(SAN_OBJ_DIR)/BitReader.o $(SAN_OBJ_DIR)/Checksum.o
	$(CXX) $(CPPFLAGS) $(SAN_CXXFLAGS) $< $(SAN_OBJ_DIR)/BitWriter.o $(SAN_OBJ_DIR)/BitReader.o $(SAN_OBJ_DIR)/Checksum.o -o $@

test: huff $(TEST_BINS)
	./test_heap
	./test_list
	./test_hash
	./test_tree
	./test_failures
	./test_bits
	bash tests/roundtrip.sh

sanitize: $(SAN_DIR)/huff $(SAN_TEST_BINS)
	./$(SAN_DIR)/test_heap
	./$(SAN_DIR)/test_list
	./$(SAN_DIR)/test_hash
	./$(SAN_DIR)/test_tree
	./$(SAN_DIR)/test_failures
	./$(SAN_DIR)/test_bits
	HUFF=./$(SAN_DIR)/huff bash tests/roundtrip.sh

bench: compare_queues
	./compare_queues

clean:
	rm -rf $(BUILD_DIR) $(SAN_DIR) $(TEST_BINS) huff compare_queues *.o
